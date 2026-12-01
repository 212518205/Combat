const app = require('./app');
const config = require('./config');
const db = require('./db');
const hosts = require('./instances/hosts');
const store = require('./instances/store');
const watchdog = require('./instances/watchdog');

const server = app.listen(config.port, config.host, () => {
  const host = hosts.list()[0];
  const [from, to] = host ? hosts.portRangeOf(host) : [0, 0];

  console.log('');
  console.log('  Kitsune Server');
  console.log(`  listening : http://${config.host}:${config.port}`);
  console.log(`  health    : GET /health`);
  console.log(`  db file   : ${db.DB_FILE}`);
  console.log(`  instances : ${store.countAlive()}/${hosts.maxInstances()} 在用`);
  if (host) {
    console.log(`  ds host   : ${host.id} ${host.mode} ${host.address}:${host.agent_port} ports ${from}-${to}`);
  }
  console.log(`  hosts file: ${hosts.filePath()}`);
  console.log('');

  if (config.jwtSecret === 'dev-secret-change-me') {
    console.warn('  [WARN] 正在使用默认 JWT_SECRET，仅可用于本地开发。');
    console.warn('         上线前请设置环境变量 JWT_SECRET=<随机长字符串>。');
    console.log('');
  }

  if (config.instances.registerKey === 'dev-register-key') {
    console.warn('  [WARN] 正在使用默认 REGISTER_KEY，DS 侧 RegisterKey 必须与之一致。');
    console.log('');
  }

  watchdog.start();
});

/** 优雅关闭：把未完成的请求处理完再退出 */
function shutdown(signal) {
  console.log(`\n[server] 收到 ${signal}，正在关闭...`);
  watchdog.stop();
  server.close(() => {
    console.log('[server] 已关闭');
    process.exit(0);
  });
  // 兜底：3 秒还没关掉就强退
  setTimeout(() => process.exit(1), 3000).unref();
}

process.on('SIGINT', () => shutdown('SIGINT'));
process.on('SIGTERM', () => shutdown('SIGTERM'));
