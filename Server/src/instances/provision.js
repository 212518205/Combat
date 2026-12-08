const { spawn } = require('child_process');
const fs = require('fs');
const path = require('path');

const config = require('../config');
const hosts = require('./hosts');

/**
 * Provision：让某台机器起一台 DS。
 *
 * 两种模式共用一个入口，差别只在「命令怎么送达」：
 *   local  —— Node 自己 spawn（开发期，Node 与 DS 同机）
 *   remote —— POST 到那台机器的 agent，由 agent 起进程（跨设备）
 *
 * 一条不变量：Node 从不认为「spawn 成功 = DS 活着」。
 * 这里的返回值只是「命令发出去了」，实例转 ready 只认 DS 自己的 register。
 */

function logDir() {
  const dir = path.join(config.dataDir, 'ds-logs');
  fs.mkdirSync(dir, { recursive: true });
  return dir;
}

function mapUrl(map, host) {
  // 允许直接写完整包路径（如 /Game/GeunjeongjeonComplex/Map/Demo_Geunjeongjeon），
  // 否则按 map_root + map 拼。地图不在 BluePrints/Maps 下时用前者。
  if (String(map).startsWith('/')) return String(map);
  const root = (host.spawn && host.spawn.map_root) || '/Game/BluePrints/Maps';
  return `${root.replace(/\/+$/, '')}/${map}`;
}

async function provisionLocal(host, map, usedPorts) {
  const spawnCfg = host.spawn || {};
  if (!spawnCfg.editor) {
    throw new Error(`host ${host.id} 缺少 spawn.editor，无法 local 起 DS`);
  }
  if (!fs.existsSync(spawnCfg.editor)) {
    // 不查的话 spawn 会抛未捕获的 error 事件，把整个 Node 进程带崩
    throw new Error(`host ${host.id} 的 spawn.editor 不存在：${spawnCfg.editor}`);
  }

  const port = await hosts.pickFreePort(host, usedPorts);
  if (!port) throw new Error(`host ${host.id} 的 port_range 里没有空端口`);

  const args = [];
  // 用 -project= 而不是裸路径：Server/Game 版 exe 不会按 KitsuneServer.uproject 去自动探测
  if (spawnCfg.project) args.push(`-project=${spawnCfg.project}`);
  args.push(
    mapUrl(map, host),
    '-server',
    `-port=${port}`,
    ...(Array.isArray(spawnCfg.extra_args) ? spawnCfg.extra_args : []),
  );

  const logFile = path.join(logDir(), `${host.id}-${port}-${Date.now()}.log`);
  const fd = fs.openSync(logFile, 'a');

  const child = spawn(spawnCfg.editor, args, {
    detached: true,
    windowsHide: true,
    stdio: ['ignore', fd, fd],
  });
  child.unref();
  fs.closeSync(fd);

  console.log(`[provision] local ${host.id} port=${port} pid=${child.pid}`);
  console.log(`[provision]   log: ${logFile}`);

  return { mode: 'local', port, pid: child.pid, log: logFile };
}

async function provisionRemote(host, map) {
  if (typeof fetch !== 'function') {
    throw new Error('当前 Node 版本没有全局 fetch，请升级到 18+');
  }

  const url = `http://${host.address}:${host.agent_port}/provision`;
  const body = {
    map,
    port_range: hosts.portRangeOf(host),
  };

  const res = await fetch(url, {
    method: 'POST',
    headers: {
      'content-type': 'application/json',
      'x-agent-token': host.token || '',
    },
    body: JSON.stringify(body),
    signal: AbortSignal.timeout(5000),
  });

  if (!res.ok) {
    const text = await res.text().catch(() => '');
    throw new Error(`agent ${host.id} 返回 ${res.status} ${text.slice(0, 200)}`);
  }

  const data = await res.json();
  if (!Number(data.port)) throw new Error(`agent ${host.id} 没有返回 port`);

  console.log(`[provision] remote ${host.id} (${host.address}) port=${data.port} pid=${data.pid || '-'}`);
  return { mode: 'remote', port: Number(data.port), pid: data.pid || null, log: data.log || null };
}

/**
 * @param {object} opts
 * @param {object} opts.host      hosts.json 里的一条
 * @param {string} opts.map       地图短名，如 Demo_Geunjeongjeon
 * @param {Set<number>} [opts.usedPorts] 该地址上已知被占用的端口
 */
async function provision({ host, map, usedPorts }) {
  if (!host) throw new Error('没有可用的 DS 机（hosts.json 为空）');
  if (host.mode === 'remote') return provisionRemote(host, map);
  return provisionLocal(host, map, usedPorts);
}

module.exports = { provision, provisionLocal, provisionRemote };
