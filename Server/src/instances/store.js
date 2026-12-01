const crypto = require('crypto');
const fs = require('fs');
const path = require('path');

const config = require('../config');

/**
 * 实例目录（control plane 的内存 + 落盘副本）。
 *
 * 生命周期：Node 进程内存说了算，instances.json 只是「重启后还能看见上次有哪些实例」的记录。
 * 为什么启动时把旧实例全标成 dead：Node 一重启，旧 DS 的下一次心跳会拿到 404，
 * 按约定它会自己退出并重新注册。留着 ready 状态只会让客户端被引到一台已经没人管的机器。
 */

const STATUS = {
  PENDING: 'pending',
  READY: 'ready',
  CLOSING: 'closing',
  DEAD: 'dead',
};

const ALIVE = new Set([STATUS.PENDING, STATUS.READY, STATUS.CLOSING]);
const MAX_DEAD_KEPT = 50;

const FILE = path.join(config.dataDir, 'instances.json');
const TMP = `${FILE}.tmp`;

let cache = null;

function newInstanceId() {
  for (let i = 0; i < 100; i += 1) {
    const id = `inst_${crypto.randomBytes(3).toString('hex')}`;
    if (!findById(id)) return id;
  }
  return `inst_${crypto.randomBytes(8).toString('hex')}`;
}

/** 32 字节 → base64url 43 字符。DS 直接存字符串，用它的 UTF-8 字节做 HMAC key */
function newSignKey() {
  return crypto.randomBytes(32).toString('base64url');
}

function save() {
  fs.mkdirSync(config.dataDir, { recursive: true });
  fs.writeFileSync(TMP, JSON.stringify(cache, null, 2), 'utf8');
  fs.renameSync(TMP, FILE);
}

function pruneDead() {
  const dead = cache.instances.filter((i) => i.status === STATUS.DEAD);
  if (dead.length <= MAX_DEAD_KEPT) return;
  const drop = new Set(dead.slice(0, dead.length - MAX_DEAD_KEPT).map((i) => i.instance_id));
  cache.instances = cache.instances.filter((i) => !drop.has(i.instance_id));
}

function load() {
  if (cache) return cache;

  try {
    const parsed = JSON.parse(fs.readFileSync(FILE, 'utf8'));
    cache = {
      version: 1,
      instances: Array.isArray(parsed.instances) ? parsed.instances : [],
    };
  } catch (err) {
    if (err.code !== 'ENOENT') {
      console.warn(`[instances] 目录文件损坏，重建（${err.message}）`);
    }
    cache = { version: 1, instances: [] };
  }

  let revived = 0;
  for (const inst of cache.instances) {
    if (inst.status !== STATUS.DEAD) {
      inst.status = STATUS.DEAD;
      inst.dead_reason = 'node restart';
      revived += 1;
    }
  }
  if (revived > 0) {
    console.log(`[instances] 启动：${revived} 个旧实例标记为 dead`);
    save();
  }
  return cache;
}

function list() {
  return load().instances;
}

function findById(instanceId) {
  return list().find((i) => i.instance_id === instanceId) || null;
}

/** 同 address:port 且还活着的实例。register 靠它做幂等 */
function findLiveByAddressPort(address, port) {
  return (
    list().find(
      (i) => i.address === address && i.port === port && ALIVE.has(i.status)
    ) || null
  );
}

/** 该账号名下还没结束的实例（enter 复用它实现断线重连） */
function findOwned(accountId) {
  return (
    list().find(
      (i) => i.owner_account_id === accountId && ALIVE.has(i.status)
    ) || null
  );
}

/** 没有主人且还有空位的 ready 实例（开发期手起 DS 时被第一个 enter 认领） */
function findUnownedReady() {
  return (
    list().find(
      (i) =>
        i.status === STATUS.READY &&
        !i.owner_account_id &&
        Number(i.players || 0) < Number(i.capacity || 0)
    ) || null
  );
}

function countAlive() {
  return list().filter((i) => ALIVE.has(i.status)).length;
}

/** 某台机器上已被占用的端口，供 provision 挑空位 */
function usedPorts(address) {
  return new Set(
    list()
      .filter((i) => ALIVE.has(i.status) && i.address === address && i.port)
      .map((i) => i.port)
  );
}

function createPending({ hostId, address, port, ownerAccountId, map, capacity }) {
  const now = Date.now();
  const inst = {
    instance_id: newInstanceId(),
    status: STATUS.PENDING,
    owner_account_id: ownerAccountId || null,
    address,
    port: port || null,
    capacity: capacity || 4,
    players: 0,
    map: map || null,
    build: null,
    host_id: hostId || null,
    sign_key: newSignKey(),
    created_at: now,
    last_heartbeat: now,
  };
  list().push(inst);
  save();
  return inst;
}

/** DS 注册回来：pending → ready，保留 owner（provision 时记下的那个账号） */
function promote(inst, { capacity, map, build }) {
  inst.status = STATUS.READY;
  inst.last_heartbeat = Date.now();
  if (Number(capacity) > 0) inst.capacity = Number(capacity);
  if (map) inst.map = map;
  if (build) inst.build = build;
  delete inst.dead_reason;
  save();
  return inst;
}

/** 手起 DS（没有 provision 记录）：直接建一个无主人的 ready 实例 */
function createReady({ address, port, capacity, map, build }) {
  const now = Date.now();
  const inst = {
    instance_id: newInstanceId(),
    status: STATUS.READY,
    owner_account_id: null,
    address,
    port,
    capacity: Number(capacity) > 0 ? Number(capacity) : 4,
    players: 0,
    map: map || null,
    build: build || null,
    host_id: null,
    sign_key: newSignKey(),
    created_at: now,
    last_heartbeat: now,
  };
  list().push(inst);
  save();
  return inst;
}

function assignOwner(inst, accountId) {
  inst.owner_account_id = accountId;
  save();
  return inst;
}

function touch(inst, { players, status }) {
  inst.last_heartbeat = Date.now();
  if (Number.isInteger(players) && players >= 0) inst.players = players;
  if (status === STATUS.CLOSING || status === STATUS.READY) inst.status = status;
  save();
  return inst;
}

function markDead(inst, reason) {
  if (!inst || inst.status === STATUS.DEAD) return inst;
  inst.status = STATUS.DEAD;
  inst.dead_reason = reason || 'unknown';
  inst.dead_at = Date.now();
  pruneDead();
  save();
  return inst;
}

function remove(instanceId) {
  const before = list().length;
  cache.instances = list().filter((i) => i.instance_id !== instanceId);
  if (cache.instances.length !== before) save();
}

/** 对外输出：永远不带 sign_key */
function toPublic(inst) {
  return {
    instance_id: inst.instance_id,
    status: inst.status,
    owner_account_id: inst.owner_account_id,
    address: inst.address,
    port: inst.port,
    capacity: inst.capacity,
    players: inst.players,
    map: inst.map,
    build: inst.build,
    created_at: inst.created_at,
    last_heartbeat: inst.last_heartbeat,
  };
}

module.exports = {
  STATUS,
  FILE,
  load,
  save,
  list,
  findById,
  findLiveByAddressPort,
  findOwned,
  findUnownedReady,
  countAlive,
  usedPorts,
  createPending,
  createReady,
  promote,
  assignOwner,
  touch,
  markDead,
  remove,
  toPublic,
  newSignKey,
};
