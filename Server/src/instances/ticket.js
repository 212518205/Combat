const crypto = require('crypto');

const config = require('../config');

/**
 * 入场票据。格式与 `P2-Instance-Allocation-Guide.md` §4 一致：
 *
 *   ticket = base64url(payload) + "." + base64url(HMAC-SHA1(sign_key, ASCII(base64url(payload))))
 *   payload = {"sub":4,"inst":"inst_7f3a91","role":"owner","exp":1795962999,"jti":"9f2c8a1b"}
 *
 * 两条硬约束，改代码时别破坏：
 *   1. 键顺序固定、无空格 —— DS 直接对收到的 base64url 字符串算 MAC，不会解析后重新序列化。
 *   2. 用 base64url 而不是标准 base64 —— 票据要进 URL，`+` `/` `=` 会被吃掉。
 *
 * 为什么是 HMAC-SHA1：UE 自带 `FSHA1::HMACBuffer`，不需要引 PlatformCrypto。
 * 5 分钟有效期的入场券用 HMAC-SHA1 强度足够（SHA-1 的碰撞攻击不影响 HMAC 的 PRF 性质）。
 */

const TTL_SEC = config.instances.ticketTtlSec;

function base64url(buf) {
  return Buffer.from(buf)
    .toString('base64')
    .replace(/\+/g, '-')
    .replace(/\//g, '_')
    .replace(/=+$/, '');
}

function fromBase64url(str) {
  const normalized = String(str).replace(/-/g, '+').replace(/_/g, '/');
  const padded = normalized + '='.repeat((4 - (normalized.length % 4)) % 4);
  return Buffer.from(padded, 'base64');
}

/** 手拼而不是 JSON.stringify：保证键顺序与无空格，两边算 MAC 才对得上 */
function payloadString({ sub, inst, role, exp, jti }) {
  return (
    `{"sub":${Number(sub)}` +
    `,"inst":${JSON.stringify(inst)}` +
    `,"role":${JSON.stringify(role)}` +
    `,"exp":${Number(exp)}` +
    `,"jti":${JSON.stringify(jti)}}`
  );
}

function macOf(payloadB64, signKey) {
  return crypto
    .createHmac('sha1', Buffer.from(String(signKey), 'utf8'))
    .update(payloadB64, 'ascii')
    .digest();
}

/**
 * 签一张票。
 * @param {object} inst    实例（用 instance_id 与 sign_key）
 * @param {number} accountId 票据主体
 * @param {'owner'|'guest'} role
 * @param {number} [ttlSec] 覆盖默认有效期（测试用）
 */
function sign(inst, accountId, role, ttlSec) {
  const ttl = Number(ttlSec) > 0 ? Number(ttlSec) : TTL_SEC;
  const exp = Math.floor(Date.now() / 1000) + ttl;
  const jti = crypto.randomBytes(4).toString('hex');

  const payload = payloadString({ sub: accountId, inst: inst.instance_id, role, exp, jti });
  const payloadB64 = base64url(Buffer.from(payload, 'utf8'));
  const mac = base64url(macOf(payloadB64, inst.sign_key));

  return {
    ticket: `${payloadB64}.${mac}`,
    exp,
    ttl,
    payload: { sub: Number(accountId), inst: inst.instance_id, role, exp, jti },
  };
}

/**
 * 本地验签。Node 自己不需要验票（票据只由 Node 签、由 DS 验），
 * 这个函数给冒烟测试和排查用，规则与 DS 侧保持一致。
 */
function verify(ticket, signKey) {
  if (typeof ticket !== 'string' || !ticket) return { ok: false, error: 'missing_ticket' };

  const parts = ticket.split('.');
  if (parts.length !== 2) return { ok: false, error: 'bad_ticket' };

  const [payloadB64, macB64] = parts;
  const expected = macOf(payloadB64, signKey);

  const got = fromBase64url(macB64);
  if (got.length !== expected.length) return { ok: false, error: 'bad_signature' };
  if (!crypto.timingSafeEqual(got, expected)) return { ok: false, error: 'bad_signature' };

  let payload;
  try {
    payload = JSON.parse(fromBase64url(payloadB64).toString('utf8'));
  } catch (_) {
    return { ok: false, error: 'bad_payload' };
  }

  if (Number(payload.exp) <= Math.floor(Date.now() / 1000)) {
    return { ok: false, error: 'ticket_expired', payload };
  }
  return { ok: true, payload };
}

function expiresIn(exp) {
  return Math.max(0, Number(exp) - Math.floor(Date.now() / 1000));
}

module.exports = { base64url, fromBase64url, sign, verify, expiresIn, TTL_SEC };
