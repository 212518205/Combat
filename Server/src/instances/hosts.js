const fs = require('fs');
const net = require('net');
const path = require('path');

const config = require('../config');

/**
 * hosts.json 的读取与缓存。
 *
 * 这里是「Node 能让哪台机器起 DS」的唯一真相源。加机器只改这个文件：
 *   - mode=local   Node 自己 spawn（开发期，Node 与 DS 同机）
 *   - mode=remote  Node POST 到该机的 agent（生产期，跨设备）
 */

let cache = null;

function fallback() {
  // 文件缺失时退回「本机 + local」，保证开发期不用先配环境就能跑
  console.warn('[hosts] 找不到 hosts.json，退回本机 local 配置');
  return {
    max_instances: 1,
    default_map: config.instances.defaultMap,
    hosts: [
      {
        id: 'h-local',
        address: '127.0.0.1',
        agent_port: 9100,
        mode: 'local',
        port_range: [7778, 7788],
        spawn: {},
      },
    ],
  };
}

function load() {
  if (cache) return cache;

  try {
    const raw = fs.readFileSync(config.instances.hostsFile, 'utf8');
    const parsed = JSON.parse(raw);
    cache = {
      max_instances: Number(parsed.max_instances) > 0 ? Number(parsed.max_instances) : 1,
      default_map: parsed.default_map || config.instances.defaultMap,
      hosts: Array.isArray(parsed.hosts) ? parsed.hosts.filter((h) => h && h.id) : [],
    };
  } catch (err) {
    if (err.code !== 'ENOENT') {
      console.error(`[hosts] ${config.instances.hostsFile} 解析失败：${err.message}`);
    }
    cache = fallback();
  }

  if (cache.hosts.length === 0) cache = fallback();
  return cache;
}

function maxInstances() {
  return load().max_instances;
}

function defaultMap() {
  return load().default_map;
}

function list() {
  return load().hosts;
}

function findById(hostId) {
  return list().find((h) => h.id === hostId) || null;
}

/**
 * 挑一台机器起新实例：优先挑当前实例数最少的，平手按配置顺序。
 *
 * 为什么要看负载：max_instances 是全局上限，不是每台机的上限。如果永远取 hosts[0]，
 * 配了第二台机器也永远空着，两台 DS 会挤在同一台上（同 address 不同端口）。
 * 手起注册的实例没有 host_id，按 address 归属到同地址的 host。
 */
function pick(aliveInstances) {
  const all = list();
  if (all.length === 0) return null;
  if (all.length === 1) return all[0];

  const loadOf = (host) =>
    (aliveInstances || []).filter((inst) => {
      if (!inst || inst.status === 'dead' || !inst.address) return false;
      if (inst.host_id) return inst.host_id === host.id;
      return inst.address === host.address;
    }).length;

  let best = all[0];
  let bestLoad = loadOf(best);
  for (const host of all.slice(1)) {
    const load = loadOf(host);
    if (load < bestLoad) {
      best = host;
      bestLoad = load;
    }
  }
  return best;
}

function portRangeOf(host) {
  const range = host && Array.isArray(host.port_range) ? host.port_range : [];
  const from = Number(range[0]);
  const to = Number(range[1]);
  if (!from || !to || to < from) return [7778, 7788];
  return [from, to];
}

/**
 * 端口探活：能 bind 上说明没被占。
 * 只用来在 port_range 里挑一个空的，真正的占用与否以 DS 注册为准。
 */
function isPortFree(port) {
  return new Promise((resolve) => {
    const probe = net.createServer();
    probe.once('error', () => resolve(false));
    probe.once('listening', () => probe.close(() => resolve(true)));
    probe.listen(port, '0.0.0.0');
  });
}

async function pickFreePort(host, usedPorts) {
  const [from, to] = portRangeOf(host);
  for (let port = from; port <= to; port += 1) {
    if (usedPorts && usedPorts.has(port)) continue;
    // eslint-disable-next-line no-await-in-loop
    if (await isPortFree(port)) return port;
  }
  return null;
}

module.exports = {
  load,
  list,
  findById,
  pick,
  maxInstances,
  defaultMap,
  portRangeOf,
  pickFreePort,
  isPortFree,
  filePath: () => path.resolve(config.instances.hostsFile),
};
