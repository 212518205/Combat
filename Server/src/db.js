const fs = require('fs');
const path = require('path');
const config = require('./config');

/**
 * 极简 JSON 文件存储。
 *
 * 为什么不用 SQLite / MySQL：
 *   Demo 阶段账号量在几百以内，一次全量读写完全够用，且零编译依赖（Windows 上装
 *   better-sqlite3 经常卡在 node-gyp）。
 *   将来换库时，把下面这几个函数改成 SQL 即可，路由层不用动。
 *
 * 写入是「先写 .tmp 再 rename」，rename 在同一分区上是原子操作，
 * 避免进程被强杀时把 db.json 写坏。
 */

const DB_FILE = path.join(config.dataDir, 'db.json');
const TMP_FILE = `${DB_FILE}.tmp`;

function emptyDb() {
  return {
    version: 1,
    nextAccountId: 1,
    accounts: [],
    refreshTokens: {},
  };
}

let cache = null;

function ensureDir() {
  fs.mkdirSync(config.dataDir, { recursive: true });
}

function load() {
  if (cache) return cache;

  ensureDir();
  try {
    const raw = fs.readFileSync(DB_FILE, 'utf8');
    const parsed = JSON.parse(raw);
    cache = {
      version: parsed.version || 1,
      nextAccountId: parsed.nextAccountId || 1,
      accounts: Array.isArray(parsed.accounts) ? parsed.accounts : [],
      refreshTokens: parsed.refreshTokens || {},
    };
  } catch (err) {
    if (err.code !== 'ENOENT') {
      // 文件损坏：先备份再重建，别直接覆盖掉用户数据
      const backup = `${DB_FILE}.corrupt.${Date.now()}`;
      try {
        fs.copyFileSync(DB_FILE, backup);
        console.error(`[db] db.json 解析失败，已备份到 ${backup}`);
      } catch (_) {
        console.error('[db] db.json 解析失败，且备份失败:', err.message);
      }
    }
    cache = emptyDb();
  }
  return cache;
}

function save() {
  ensureDir();
  fs.writeFileSync(TMP_FILE, JSON.stringify(cache, null, 2), 'utf8');
  fs.renameSync(TMP_FILE, DB_FILE);
}

function normalizeEmail(email) {
  return String(email || '').trim().toLowerCase();
}

function findAccountByEmail(email) {
  const normalized = normalizeEmail(email);
  return load().accounts.find((a) => a.email === normalized) || null;
}

function findAccountById(accountId) {
  return load().accounts.find((a) => a.account_id === accountId) || null;
}

function createAccount({ email, passwordHash, displayName }) {
  const db = load();
  const account = {
    account_id: db.nextAccountId++,
    email: normalizeEmail(email),
    password_hash: passwordHash,
    display_name: displayName,
    created_at: Date.now(),
    email_verified: false, // 预留给「邮箱验证码 / 验证邮件」
  };
  db.accounts.push(account);
  save();
  return account;
}

// ------- refresh token（可撤销） -------

function addRefreshToken(jti, accountId, expiresAt) {
  const db = load();
  db.refreshTokens[jti] = { account_id: accountId, expires_at: expiresAt };
  save();
}

function findRefreshToken(jti) {
  if (!jti) return null;
  const entry = load().refreshTokens[jti];
  if (!entry) return null;
  if (entry.expires_at <= Date.now()) {
    removeRefreshToken(jti);
    return null;
  }
  return entry;
}

function removeRefreshToken(jti) {
  const db = load();
  if (db.refreshTokens[jti]) {
    delete db.refreshTokens[jti];
    save();
  }
}

/** 顺手回收过期 token，避免文件无限增长 */
function removeExpiredRefreshTokens() {
  const db = load();
  const now = Date.now();
  let changed = false;
  for (const [jti, entry] of Object.entries(db.refreshTokens)) {
    if (!entry || entry.expires_at <= now) {
      delete db.refreshTokens[jti];
      changed = true;
    }
  }
  if (changed) save();
}

module.exports = {
  DB_FILE,
  load,
  save,
  normalizeEmail,
  findAccountByEmail,
  findAccountById,
  createAccount,
  addRefreshToken,
  findRefreshToken,
  removeRefreshToken,
  removeExpiredRefreshTokens,
};
