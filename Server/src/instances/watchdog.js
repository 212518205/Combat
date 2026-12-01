const config = require('../config');
const store = require('./store');

/**
 * 心跳看门狗。
 *
 * 只做一件事：把已经不说话的实例标成 dead，让它从可分配集合里消失。
 * 判死条件：
 *   - pending 超过 pendingTimeoutMs 还没 register（provision 了但 DS 起不来）
 *   - ready/closing 超过 heartbeatMissMs 没有心跳（连续 3 个间隔）
 *
 * 不主动杀进程：实例回收属于 P6，这里只负责「不再把玩家引过去」。
 */

const STATUS = store.STATUS;
let timer = null;

function tick() {
  const now = Date.now();

  for (const inst of store.list()) {
    if (inst.status === STATUS.DEAD) continue;

    if (inst.status === STATUS.PENDING) {
      if (now - (inst.created_at || 0) > config.instances.pendingTimeoutMs) {
        store.markDead(inst, 'provision 后未注册');
        console.warn(`[watchdog] ${inst.instance_id} → dead（下发 provision 后未注册）`);
      }
      continue;
    }

    const silence = now - (inst.last_heartbeat || 0);
    if (silence > config.instances.heartbeatMissMs) {
      store.markDead(inst, `心跳超时 ${Math.round(silence / 1000)}s`);
      console.warn(
        `[watchdog] ${inst.instance_id} → dead（${Math.round(silence / 1000)}s 没有心跳）`
      );
    }
  }
}

function start(intervalMs) {
  if (timer) return;
  timer = setInterval(tick, Number(intervalMs) > 0 ? Number(intervalMs) : 1000);
  if (timer.unref) timer.unref(); // 不阻止进程退出
}

function stop() {
  if (!timer) return;
  clearInterval(timer);
  timer = null;
}

module.exports = { start, stop, tick };
