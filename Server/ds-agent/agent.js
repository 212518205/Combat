const { spawn } = require('child_process');
const fs = require('fs');
const http = require('http');
const net = require('net');
const path = require('path');

/**
 * Kitsune DS Agent —— 跑在 DS 机上的极简 HTTP 服务。
 *
 * 唯一职责：收到 Node 的指示后，在本机起一台 DS 进程，然后立刻返回。
 * 它**不判断 DS 是否活着**：真正算数的是 DS 自己去 POST /instances/register。
 *
 * 为什么要有它：Node 可能在一台机器上，DS 在另一台。让 Node 直接 SSH/spawn 别处的进程
 * 需要额外的凭据与平台适配；换成「每台 DS 机跑一个 agent，Node 只发一条 HTTP」最省事，
 * 而且 agent 天然知道本机的路径、端口区间和启动参数。
 *
 * 端口与地图由本机规则决定，命令行里不传身份、不传密钥——这是准入链的不变量之一。
 */

const CONFIG_FILE = process.env.AGENT_CONFIG || path.join(__dirname, 'agent.config.json');

function loadConfig() {
  try {
    return JSON.parse(fs.readFileSync(CONFIG_FILE, 'utf8'));
  } catch (err) {
    console.error(`[agent] 读不到配置 ${CONFIG_FILE}：${err.message}`);
    process.exit(1);
  }
}

const config = loadConfig();
const portRange = Array.isArray(config.port_range) ? config.port_range : [7778, 7788];
const logDir = path.resolve(__dirname, config.log_dir || '../data/ds-logs');

fs.mkdirSync(logDir, { recursive: true });

/** 已由本 agent 起过的进程：port -> { pid, child, started_at, map } */
const children = new Map();

function isPortFree(port) {
  return new Promise((resolve) => {
    const probe = net.createServer();
    probe.once('error', () => resolve(false));
    probe.once('listening', () => probe.close(() => resolve(true)));
    probe.listen(port, '0.0.0.0');
  });
}

async function pickPort(preferred) {
  const [from, to] = Array.isArray(preferred) && preferred.length === 2 ? preferred : portRange;
  for (let port = from; port <= to; port += 1) {
    if (children.has(port)) continue;
    // eslint-disable-next-line no-await-in-loop
    if (await isPortFree(port)) return port;
  }
  return null;
}

function mapUrl(map) {
  const root = (config.map_root || '/Game/BluePrints/Maps').replace(/\/+$/, '');
  return `${root}/${map || 'Demo_Geunjeongjeon'}`;
}

function startDs(port, map) {
  const args = [
    config.project,
    mapUrl(map),
    '-server',
    `-port=${port}`,
    ...(Array.isArray(config.extra_args) ? config.extra_args : []),
  ];

  const logFile = path.join(logDir, `agent-${port}-${Date.now()}.log`);
  const fd = fs.openSync(logFile, 'a');

  const child = spawn(config.editor, args, {
    detached: true,
    windowsHide: true,
    stdio: ['ignore', fd, fd],
  });
  child.unref();
  fs.closeSync(fd);

  child.on('exit', (code, signal) => {
    children.delete(port);
    console.log(`[agent] DS :${port} 退出 code=${code} signal=${signal || '-'}`);
  });

  children.set(port, { pid: child.pid, child, started_at: Date.now(), map: map || null, log: logFile });
  return { port, pid: child.pid, log: logFile };
}

function stopDs(port) {
  const entry = children.get(port);
  if (!entry) return false;
  try {
    process.kill(entry.pid);
  } catch (_) {
    // 进程可能已经没了，忽略
  }
  children.delete(port);
  return true;
}

function readBody(req, limitBytes = 8 * 1024) {
  return new Promise((resolve, reject) => {
    let size = 0;
    const chunks = [];
    req.on('data', (chunk) => {
      size += chunk.length;
      if (size > limitBytes) {
        reject(new Error('body too large'));
        req.destroy();
        return;
      }
      chunks.push(chunk);
    });
    req.on('end', () => {
      const raw = Buffer.concat(chunks).toString('utf8').trim();
      if (!raw) return resolve({});
      try {
        resolve(JSON.parse(raw));
      } catch (_) {
        reject(new Error('bad json'));
      }
    });
    req.on('error', reject);
  });
}

function send(res, status, payload) {
  const body = JSON.stringify(payload);
  res.writeHead(status, { 'content-type': 'application/json; charset=utf-8' });
  res.end(body);
}

function authorized(req) {
  if (!config.token) return true; // 没配 token 就不校验（只适合完全隔离的开发网）
  return String(req.headers['x-agent-token'] || '') === String(config.token);
}

const server = http.createServer(async (req, res) => {
  const url = new URL(req.url, 'http://agent');

  if (req.method === 'GET' && url.pathname === '/health') {
    return send(res, 200, {
      ok: true,
      service: 'kitsune-ds-agent',
      children: children.size,
      ports: [...children.keys()],
    });
  }

  if (!authorized(req)) {
    return send(res, 401, { error: 'bad_agent_token' });
  }

  if (req.method === 'POST' && url.pathname === '/provision') {
    let body;
    try {
      body = await readBody(req);
    } catch (err) {
      return send(res, 400, { error: 'bad_json_body' });
    }

    const port = await pickPort(body.port_range);
    if (!port) return send(res, 409, { error: 'no_free_port' });

    try {
      const result = startDs(port, body.map);
      console.log(`[agent] provision map=${body.map || 'Demo_Geunjeongjeon'} port=${port} pid=${result.pid}`);
      return send(res, 200, result);
    } catch (err) {
      console.error(`[agent] spawn 失败：${err.message}`);
      return send(res, 500, { error: 'spawn_failed', detail: err.message });
    }
  }

  if (req.method === 'GET' && url.pathname === '/children') {
    return send(res, 200, {
      children: [...children.entries()].map(([port, c]) => ({
        port,
        pid: c.pid,
        map: c.map,
        started_at: c.started_at,
        log: c.log,
      })),
    });
  }

  if (req.method === 'POST' && url.pathname === '/shutdown') {
    let body;
    try {
      body = await readBody(req);
    } catch (_) {
      return send(res, 400, { error: 'bad_json_body' });
    }
    const port = Number(body.port);
    if (!port) return send(res, 400, { error: 'bad_port' });
    const stopped = stopDs(port);
    return send(res, stopped ? 200 : 404, { ok: stopped });
  }

  return send(res, 404, { error: 'not_found', path: url.pathname });
});

server.listen(config.agent_port, '0.0.0.0', () => {
  console.log('');
  console.log('  Kitsune DS Agent');
  console.log(`  listening : http://0.0.0.0:${config.agent_port}`);
  console.log(`  editor    : ${config.editor}`);
  console.log(`  project   : ${config.project}`);
  console.log(`  ports     : ${portRange[0]}-${portRange[1]}`);
  console.log(`  logs      : ${logDir}`);
  console.log(`  token     : ${config.token ? '已配置' : '未配置（不校验，仅限隔离网络）'}`);
  console.log('');
});

process.on('SIGINT', () => {
  console.log('\n[agent] 收到 SIGINT，仅退出 agent 本身，已起的 DS 继续运行。');
  process.exit(0);
});
