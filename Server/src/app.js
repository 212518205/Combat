const express = require('express');

const { authRouter, meRouter } = require('./auth');
const { router: instancesRouter } = require('./instances/router');
const { requestLogger } = require('./middleware');

const app = express();

// 客户端只发 JSON，限制体积防止误传大文件
app.use(express.json({ limit: '32kb' }));
app.use(requestLogger);

/**
 * 健康检查。
 * 联调第一步先 curl 这个 —— 200 说明进程和端口都通，
 * 再去怀疑业务逻辑和 token。
 */
app.get('/health', (req, res) => {
  res.json({ ok: true, service: 'kitsune-server', time: Date.now() });
});

app.use('/auth', authRouter);
app.use(meRouter); // GET /me —— 世界进程校验玩家身份用
app.use('/instances', instancesRouter); // P2 实例分配：注册 / 心跳 / 分配 / 签票

// ---------------------------------------------------------------- 后续扩展位置
// P1: app.use('/rooms', require('./rooms'));       房间注册 / 列表 / 心跳
// P2: 聊天走 WebSocket，在 index.js 里 upgrade，不放这里
// P3: app.use('/leaderboard', require('./leaderboard')); 排行上报 / 查询
// P4: app.use('/friends', require('./friends'));   好友关系

// 404
app.use((req, res) => {
  res.status(404).json({ error: 'not_found', path: req.originalUrl });
});

// 统一错误处理：JSON 解析失败、限流之外的异常都落这里
// eslint-disable-next-line no-unused-vars
app.use((err, req, res, next) => {
  if (err && err.type === 'entity.parse.failed') {
    return res.status(400).json({ error: 'bad_json_body' });
  }
  console.error('[error]', err);
  return res.status(500).json({ error: 'internal_error' });
});

module.exports = app;
