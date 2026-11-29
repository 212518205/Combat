const express = require('express');
const bcrypt = require('bcryptjs');
const jwt = require('jsonwebtoken');
const crypto = require('crypto');

const config = require('./config');
const db = require('./db');
const { requireAuth, rateLimit } = require('./middleware');

const router = express.Router();
const limiter = rateLimit(config.rateLimit);

const EMAIL_RE = /^[^\s@]+@[^\s@]+\.[^\s@]+$/;

// ---------------------------------------------------------------- helpers

function signAccessToken(accountId) {
  return jwt.sign({ sub: accountId, typ: 'access' }, config.jwtSecret, {
    expiresIn: config.accessTtlSec,
  });
}

function signRefreshToken(accountId) {
  const jti = crypto.randomUUID();
  const token = jwt.sign({ sub: accountId, typ: 'refresh' }, config.jwtSecret, {
    expiresIn: config.refreshTtlSec,
    jwtid: jti,
  });
  // 存进库，才能「踢下线」和「换设备登录后旧 token 依然可撤销」
  db.addRefreshToken(jti, accountId, Date.now() + config.refreshTtlSec * 1000);
  return token;
}

/** 对外只暴露安全字段，永远不要吐 password_hash */
function toPublicAccount(account) {
  return {
    account_id: account.account_id,
    email: account.email,
    display_name: account.display_name,
  };
}

function parseCredentials(req) {
  const body = req.body || {};
  return {
    email: String(body.email || '').trim().toLowerCase(),
    password: String(body.password || ''),
  };
}

// ---------------------------------------------------------------- routes

/**
 * 注册
 * POST /auth/register  { email, password, display_name? }
 * -> 200 { account_id }
 */
router.post('/register', limiter, async (req, res, next) => {
  try {
    const { email, password } = parseCredentials(req);
    const body = req.body || {};
    const displayName =
      String(body.display_name || '').trim() || email.split('@')[0] || 'Player';

    if (!EMAIL_RE.test(email)) {
      return res.status(400).json({ error: 'invalid_email' });
    }
    if (password.length < 6) {
      return res.status(400).json({ error: 'password_too_short' });
    }
    if (displayName.length > 24) {
      return res.status(400).json({ error: 'display_name_too_long' });
    }
    if (db.findAccountByEmail(email)) {
      return res.status(409).json({ error: 'email_exists' });
    }

    const passwordHash = await bcrypt.hash(password, config.bcryptRounds);
    const account = db.createAccount({ email, passwordHash, displayName });

    return res.json({ account_id: account.account_id });
  } catch (err) {
    return next(err);
  }
});

/**
 * 登录
 * POST /auth/login  { email, password }
 * -> 200 { account_id, display_name, access_token, refresh_token, expires_in }
 */
router.post('/login', limiter, async (req, res, next) => {
  try {
    const { email, password } = parseCredentials(req);

    const account = email ? db.findAccountByEmail(email) : null;
    const passwordOk = account
      ? await bcrypt.compare(password, account.password_hash)
      : false;

    // 故意不区分「邮箱不存在」和「密码错」，避免被枚举账号
    if (!account || !passwordOk) {
      return res.status(401).json({ error: 'bad_credentials' });
    }

    db.removeExpiredRefreshTokens(); // 顺手清理，避免文件膨胀

    return res.json({
      account_id: account.account_id,
      display_name: account.display_name,
      access_token: signAccessToken(account.account_id),
      refresh_token: signRefreshToken(account.account_id),
      expires_in: config.accessTtlSec,
    });
  } catch (err) {
    return next(err);
  }
});

/**
 * 刷新 access_token
 * POST /auth/refresh  { refresh_token }
 * -> 200 { access_token, expires_in }
 *
 * 这里刻意不轮换 refresh_token：UE 客户端只需保存一次，实现简单。
 * 想更安全可以改成一次性轮换，但要同步改客户端。
 */
router.post('/refresh', limiter, (req, res) => {
  const token = String((req.body || {}).refresh_token || '');

  let payload;
  try {
    payload = jwt.verify(token, config.jwtSecret);
  } catch (err) {
    return res.status(401).json({ error: 'bad_refresh_token' });
  }

  if (payload.typ !== 'refresh') {
    return res.status(401).json({ error: 'wrong_token_type' });
  }
  if (!db.findRefreshToken(payload.jti)) {
    return res.status(401).json({ error: 'refresh_revoked' });
  }

  const account = db.findAccountById(payload.sub);
  if (!account) {
    return res.status(401).json({ error: 'no_account' });
  }

  return res.json({
    access_token: signAccessToken(account.account_id),
    expires_in: config.accessTtlSec,
  });
});

/**
 * 登出：撤销 refresh_token
 * POST /auth/logout  { refresh_token }
 */
router.post('/logout', (req, res) => {
  const token = String((req.body || {}).refresh_token || '');
  try {
    const payload = jwt.verify(token, config.jwtSecret);
    db.removeRefreshToken(payload.jti);
  } catch (_) {
    // 已经无效的 token，登出视为成功
  }
  return res.json({ ok: true });
});

/**
 * 用 token 换身份。
 * 客户端和「世界进程（DS/Listen）」都用它校验玩家身份。
 * GET /me  Authorization: Bearer <access_token>
 * -> 200 { account_id, email, display_name }
 */
function handleGetMe(req, res) {
  const account = db.findAccountById(req.auth.sub);
  if (!account) {
    return res.status(401).json({ error: 'no_account' });
  }
  return res.json(toPublicAccount(account));
}

// 同时提供 GET /me（文档主路径）和 GET /auth/me（归类在 auth 下）两个入口
const meRouter = express.Router();
meRouter.get('/me', requireAuth, handleGetMe);
router.get('/me', requireAuth, handleGetMe);

module.exports = { authRouter: router, meRouter };
