const express = require('express');

const config = require('../config');
const { requireAuth } = require('../middleware');
const hosts = require('./hosts');
const provision = require('./provision');
const store = require('./store');
const ticket = require('./ticket');

const router = express.Router();

/**
 * 实例分配与准入接口。契约见 `Docs/Design/P2-Instance-Allocation-Guide.md` §3。
 *
 * 不挂限流：心跳 5s 一次、客户端轮询 1s 一次，都超过 account 接口的 20 次/分钟。
 */

const STATUS = store.STATUS;

function normalizeAddress(raw) {
  if (!raw) return null;
  let addr = String(raw).trim();
  if (addr.startsWith('::ffff:')) addr = addr.slice(7);
  if (addr === '::1') addr = '127.0.0.1';
  return addr || null;
}

function checkRegisterKey(body) {
  return Boolean(body && body.register_key) &&
    body.register_key === config.instances.registerKey;
}

function registerPayload(inst) {
  return {
    instance_id: inst.instance_id,
    sign_key: inst.sign_key,
    heartbeat_interval: config.instances.heartbeatIntervalSec,
    ticket_ttl: config.instances.ticketTtlSec,
  };
}

/** enter 与 GET /:id 共用的返回体：pending 只给 id，ready 才给地址与票 */
function respondWithInstance(res, inst, accountId) {
  if (inst.status === STATUS.DEAD) {
    return res.status(410).json({ error: 'instance_dead' });
  }
  if (inst.status === STATUS.PENDING) {
    return res.status(202).json({
      instance_id: inst.instance_id,
      state: STATUS.PENDING,
      poll_after_ms: config.instances.pollAfterMs,
    });
  }
  if (inst.status === STATUS.CLOSING) {
    return res.status(409).json({ error: 'instance_closing' });
  }

  // 每次请求重新签：避免客户端拿着快到期的票去连
  const signed = ticket.sign(inst, accountId, 'owner');
  return res.json({
    instance_id: inst.instance_id,
    state: STATUS.READY,
    address: inst.address,
    port: inst.port,
    ticket: signed.ticket,
    expires_in: ticket.expiresIn(signed.exp),
  });
}

// ---------------------------------------------------------------- DS → Node

/**
 * DS 注册。
 * 401 bad_register_key：配置里的密钥不对，DS 应直接退出（拿不到 sign_key 就验不了票）。
 * 409 duplicate：同一 address:port 已经注册过，**仍返回同一个 instance_id 与同一把 sign_key**，
 *   DS 重启不会产生幽灵实例，按成功处理即可。
 */
router.post('/register', (req, res) => {
  const body = req.body || {};

  if (!checkRegisterKey(body)) {
    return res.status(401).json({ error: 'bad_register_key' });
  }

  const port = Number(body.port);
  if (!Number.isInteger(port) || port <= 0 || port > 65535) {
    return res.status(400).json({ error: 'bad_port' });
  }

  // DS 自己不知道对外可达 IP（多网卡 / NAT / 容器），默认用连接来源兜底
  const address = normalizeAddress(body.address) || normalizeAddress(req.socket.remoteAddress);

  const existing = store.findLiveByAddressPort(address, port);
  if (existing && existing.status === STATUS.READY) {
    store.touch(existing, { players: existing.players });
    console.log(`[instances] register duplicate ${existing.instance_id} ${address}:${port}`);
    return res.status(409).json({ error: 'duplicate', ...registerPayload(existing) });
  }

  const inst = existing
    ? store.promote(existing, body)
    : store.createReady({ address, port, capacity: body.capacity, map: body.map, build: body.build });

  console.log(
    `[instances] register ok ${inst.instance_id} ${address}:${port} ` +
    `owner=${inst.owner_account_id || '-'} map=${inst.map || '-'}`
  );
  return res.json(registerPayload(inst));
});

/**
 * 心跳，每 heartbeat_interval 秒一次。
 * 404 表示 Node 已不认识这台 DS（Node 重启过），DS 应主动退出。
 */
router.post('/:id/heartbeat', (req, res) => {
  const inst = store.findById(req.params.id);
  if (!inst || inst.status === STATUS.DEAD) {
    return res.status(404).json({ error: 'instance_unknown' });
  }

  const body = req.body || {};
  store.touch(inst, { players: body.players, status: body.status });

  return res.json({
    ok: true,
    action: 'none', // 留给以后的 drain（请主动关闭）
    heartbeat_interval: config.instances.heartbeatIntervalSec,
  });
});

/** 主动退出。不是必需，心跳超时会兜底 */
router.post('/:id/deregister', (req, res) => {
  if (!checkRegisterKey(req.body)) {
    return res.status(401).json({ error: 'bad_register_key' });
  }

  const inst = store.findById(req.params.id);
  if (!inst) return res.status(404).json({ error: 'instance_unknown' });

  store.markDead(inst, 'deregistered');
  console.log(`[instances] deregister ${inst.instance_id}`);
  return res.json({ ok: true });
});

// ---------------------------------------------------------------- Client → Node

/**
 * 请求进入自己的世界。
 *
 * 200 直接可用 / 202 等待注册 / 409 容量满 / 503 起不来。
 * 幂等：该账号已有 pending 或 ready 的实例时，原样返回那个实例（断线重连靠这条）。
 */
router.post('/enter', requireAuth, async (req, res, next) => {
  try {
    const accountId = Number(req.auth.sub);
    const map = String((req.body && req.body.map) || hosts.defaultMap());

    // 1. 自己已经有实例了 → 复用
    const own = store.findOwned(accountId);
    if (own) {
      console.log(`[instances] enter uid=${accountId} 复用 ${own.instance_id} (${own.status})`);
      return respondWithInstance(res, own, accountId);
    }

    // 2. 有还没主人的空闲实例 → 认领（开发期手起 DS 走这条）
    const idle = store.findUnownedReady();
    if (idle) {
      store.assignOwner(idle, accountId);
      console.log(`[instances] enter uid=${accountId} 认领空闲实例 ${idle.instance_id}`);
      return respondWithInstance(res, idle, accountId);
    }

    // 3. 容量不够 → 拒绝，不要让玩家排队
    if (store.countAlive() >= hosts.maxInstances()) {
      return res.status(409).json({ error: 'capacity_full' });
    }

    // 4. 下发 provision，转 pending 等 DS 注册回来
    const host = hosts.pick(store.list());
    if (!host) return res.status(503).json({ error: 'no_host' });

    let spawned;
    try {
      spawned = await provision.provision({
        host,
        map,
        usedPorts: store.usedPorts(host.address),
      });
    } catch (err) {
      console.error(`[instances] provision 失败 uid=${accountId}: ${err.message}`);
      return res.status(503).json({ error: 'provision_failed' });
    }

    const inst = store.createPending({
      hostId: host.id,
      address: host.address,
      port: spawned.port,
      ownerAccountId: accountId,
      map,
    });

    console.log(
      `[instances] enter uid=${accountId} 新建 ${inst.instance_id} ` +
      `等待注册 ${host.address}:${spawned.port}`
    );
    return respondWithInstance(res, inst, accountId);
  } catch (err) {
    return next(err);
  }
});

/**
 * 轮询实例状态。
 * 只有 owner 能拿到 address / ticket；pending 阶段只回 state。
 */
router.get('/:id', requireAuth, (req, res) => {
  const accountId = Number(req.auth.sub);
  const inst = store.findById(req.params.id);

  if (!inst) return res.status(404).json({ error: 'instance_not_found' });
  if (inst.status === STATUS.DEAD) return res.status(410).json({ error: 'instance_dead' });
  if (inst.owner_account_id !== accountId) return res.status(403).json({ error: 'not_owner' });

  if (inst.status === STATUS.PENDING) {
    return res.json({
      instance_id: inst.instance_id,
      state: STATUS.PENDING,
      poll_after_ms: config.instances.pollAfterMs,
    });
  }
  return respondWithInstance(res, inst, accountId);
});

// ---------------------------------------------------------------- 调试

/** GET /instances?key=<register_key> 看目录全貌，排查用 */
router.get('/', (req, res) => {
  if (String(req.query.key || '') !== config.instances.registerKey) {
    return res.status(401).json({ error: 'bad_register_key' });
  }
  return res.json({
    max_instances: hosts.maxInstances(),
    default_map: hosts.defaultMap(),
    hosts: hosts.list().map((h) => ({
      id: h.id,
      address: h.address,
      mode: h.mode,
      agent_port: h.agent_port,
    })),
    instances: store.list().map(store.toPublic),
  });
});

module.exports = { router };
