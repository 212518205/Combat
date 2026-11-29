const jwt = require('jsonwebtoken');
const config = require('./config');

/**
 * 请求日志：打印 方法 路径 状态码 耗时。
 * 联调时最有用的一行日志 —— 能立刻区分「请求没到」和「到了但被拒」。
 */
function requestLogger(req, res, next) {
  const startedAt = Date.now();
  res.on('finish', () => {
    const ms = Date.now() - startedAt;
    console.log(
      `[${new Date().toISOString()}] ${req.method} ${req.originalUrl} -> ${res.statusCode} (${ms}ms)`
    );
  });
  next();
}

/**
 * 简易内存限流。
 * 目的不是防住 DDoS，而是防止自己调试时把密码试爆、以及误写死循环打爆服务。
 */
function rateLimit({ windowMs, max }) {
  const hits = new Map();

  const timer = setInterval(() => {
    const now = Date.now();
    for (const [key, entry] of hits) {
      if (now > entry.resetAt) hits.delete(key);
    }
  }, windowMs);
  if (timer.unref) timer.unref(); // 不阻止进程退出

  return function rateLimitMiddleware(req, res, next) {
    const key = `${req.ip}:${req.path}`;
    const now = Date.now();
    let entry = hits.get(key);
    if (!entry || now > entry.resetAt) {
      entry = { count: 0, resetAt: now + windowMs };
      hits.set(key, entry);
    }
    entry.count += 1;

    if (entry.count > max) {
      res.set('Retry-After', String(Math.ceil((entry.resetAt - now) / 1000)));
      return res.status(429).json({ error: 'too_many_requests' });
    }
    return next();
  };
}

/**
 * 校验 access_token。
 * 注意：refresh_token 不能当 access 用，靠 typ 字段挡住。
 */
function requireAuth(req, res, next) {
  const header = req.headers.authorization || '';
  const token = header.replace(/^Bearer\s+/i, '').trim();

  if (!token) {
    return res.status(401).json({ error: 'missing_token' });
  }

  try {
    const payload = jwt.verify(token, config.jwtSecret);
    if (payload.typ !== 'access') {
      return res.status(401).json({ error: 'wrong_token_type' });
    }
    req.auth = payload;
    return next();
  } catch (err) {
    const code = err && err.name === 'TokenExpiredError' ? 'token_expired' : 'bad_token';
    return res.status(401).json({ error: code });
  }
}

module.exports = { requestLogger, rateLimit, requireAuth };
