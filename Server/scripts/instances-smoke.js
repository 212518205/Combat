/* eslint-disable no-console */
const ticket = require('../src/instances/ticket');

/**
 * P2 实例接口冒烟测试。
 *
 * 用法：
 *   npm start                 # 另一个终端
 *   npm run smoke:instances
 *
 * 它不启动真正的 DS：先自己 POST /instances/register 冒充一台 DS，
 * 再用客户端身份 enter 把它认领下来 —— 这样验证的是「接口契约」，
 * 不依赖编辑器路径、端口或 UE 是否编译成功。
 *
 * 会留下两个测试账号（smoke-instances@example.com / smoke-instances-b@example.com），
 * 重复跑是安全的。
 */

const BASE = process.env.BASE_URL || 'http://127.0.0.1:8080';
const REGISTER_KEY = process.env.REGISTER_KEY || 'dev-register-key';
const FAKE_DS_PORT = Number(process.env.FAKE_DS_PORT || 7799);

let passed = 0;
let failed = 0;

function ok(name, extra) {
  passed += 1;
  console.log(`  [OK]   ${name}${extra ? ` — ${extra}` : ''}`);
}

function bad(name, detail) {
  failed += 1;
  console.log(`  [FAIL] ${name}${detail ? ` — ${detail}` : ''}`);
}

function check(name, condition, detail) {
  if (condition) ok(name, detail);
  else bad(name, detail);
  return condition;
}

async function call(method, path, { token, body, key } = {}) {
  const headers = { 'content-type': 'application/json' };
  if (token) headers.authorization = `Bearer ${token}`;
  if (key !== undefined) headers['x-test'] = key;

  const res = await fetch(`${BASE}${path}`, {
    method,
    headers,
    body: body === undefined ? undefined : JSON.stringify(body),
  });

  let data = null;
  try {
    data = await res.json();
  } catch (_) {
    data = null;
  }
  return { status: res.status, data };
}

async function loginOrRegister(email, displayName) {
  await fetch(`${BASE}/auth/register`, {
    method: 'POST',
    headers: { 'content-type': 'application/json' },
    body: JSON.stringify({ email, password: 'smoke123', display_name: displayName }),
  });

  const login = await call('POST', '/auth/login', { body: { email, password: 'smoke123' } });
  if (login.status !== 200) {
    throw new Error(`登录失败 ${login.status} ${JSON.stringify(login.data)}`);
  }
  return { token: login.data.access_token, accountId: login.data.account_id };
}

async function main() {
  console.log(`\n实例接口冒烟测试  base=${BASE}\n`);

  const health = await call('GET', '/health');
  if (!check('0. health', health.status === 200, `status=${health.status}`)) return;

  // ---- DS 注册
  const regBody = {
    register_key: REGISTER_KEY,
    port: FAKE_DS_PORT,
    address: '127.0.0.1',
    capacity: 4,
    map: 'Demo_Geunjeongjeon',
    build: 'smoke',
  };
  const reg = await call('POST', '/instances/register', { body: regBody });
  const registered = reg.status === 200 || reg.status === 409;
  if (!check('1. register', registered, `status=${reg.status} ${reg.data && reg.data.error}`)) return;

  const fakeId = reg.data.instance_id;
  const signKey = reg.data.sign_key;
  check('   sign_key 为 43 字符 base64url', typeof signKey === 'string' && signKey.length === 43, `${(signKey || '').length} 字符`);
  check('   下发 heartbeat_interval / ticket_ttl', Boolean(reg.data.heartbeat_interval && reg.data.ticket_ttl));

  const reg2 = await call('POST', '/instances/register', { body: regBody });
  check(
    '2. 重复 register 幂等',
    reg2.status === 409 && reg2.data.instance_id === fakeId && reg2.data.sign_key === signKey,
    `status=${reg2.status} id=${reg2.data && reg2.data.instance_id}`
  );

  const badKey = await call('POST', '/instances/register', {
    body: { ...regBody, register_key: 'wrong-key' },
  });
  check('3. 错的 register_key → 401', badKey.status === 401, `status=${badKey.status}`);

  // ---- 客户端 enter
  const a = await loginOrRegister('smoke-instances@example.com', 'SmokeA');
  const enter = await call('POST', '/instances/enter', { token: a.token, body: { map: 'Demo_Geunjeongjeon' } });

  let instanceId = enter.data && enter.data.instance_id;
  let finalState = enter;

  if (enter.status === 202) {
    ok('4. enter → 202 pending', `instance_id=${instanceId}`);
    for (let i = 0; i < 15; i += 1) {
      // eslint-disable-next-line no-await-in-loop
      await new Promise((r) => setTimeout(r, 1000));
      // eslint-disable-next-line no-await-in-loop
      finalState = await call('GET', `/instances/${instanceId}`, { token: a.token });
      if (finalState.status === 200) break;
    }
  }

  check(
    '4. enter 返回可用实例',
    finalState.status === 200 && Boolean(finalState.data.ticket),
    `status=${finalState.status} ${(finalState.data && finalState.data.error) || ''}`
  );
  if (finalState.status !== 200) {
    console.log('\n  提示：返回 202 说明 Node 去 provision 真 DS 了（hosts.json 的 local 模式）。');
    console.log('        想只测接口，先确认 8080 上跑的是本服务，且没有别的实例占着名额。\n');
    return;
  }

  instanceId = finalState.data.instance_id;
  const firstTicket = finalState.data.ticket;

  check('   返回 address / port', Boolean(finalState.data.address && finalState.data.port), `${finalState.data.address}:${finalState.data.port}`);

  // ---- 票据
  const verified = ticket.verify(firstTicket, signKey);
  check(
    '5. 票据签名可验',
    verified.ok && verified.payload.sub === a.accountId && verified.payload.inst === instanceId && verified.payload.role === 'owner',
    verified.ok ? `sub=${verified.payload.sub} inst=${verified.payload.inst} role=${verified.payload.role}` : verified.error
  );

  const tampered = firstTicket.slice(0, -1) + (firstTicket.endsWith('A') ? 'B' : 'A');
  const tamperResult = ticket.verify(tampered, signKey);
  check('6. 改一个字符 → bad_signature', !tamperResult.ok && tamperResult.error === 'bad_signature', tamperResult.error || 'still ok');

  const wrongKey = ticket.verify(firstTicket, 'some-other-key');
  check('   换一把 key → bad_signature', !wrongKey.ok && wrongKey.error === 'bad_signature', wrongKey.error || 'still ok');

  // ---- 幂等与权限
  const again = await call('POST', '/instances/enter', { token: a.token });
  check(
    '7. 同账号再次 enter → 同一实例、新票据',
    again.status === 200 && again.data.instance_id === instanceId && again.data.ticket !== firstTicket,
    `status=${again.status} id=${again.data && again.data.instance_id}`
  );

  const b = await loginOrRegister('smoke-instances-b@example.com', 'SmokeB');
  const notOwner = await call('GET', `/instances/${instanceId}`, { token: b.token });
  check('8. 非 owner 取实例 → 403', notOwner.status === 403, `status=${notOwner.status} ${notOwner.data && notOwner.data.error}`);

  const noToken = await call('GET', `/instances/${instanceId}`);
  check('   无 token → 401', noToken.status === 401, `status=${noToken.status}`);

  // ---- 心跳与注销
  const hb = await call('POST', `/instances/${instanceId}/heartbeat`, { body: { players: 1, status: 'ready' } });
  check('9. heartbeat', hb.status === 200 && hb.data.action === 'none', `status=${hb.status}`);

  const hbUnknown = await call('POST', '/instances/inst_000000/heartbeat', { body: {} });
  check('   未知实例心跳 → 404（DS 应退出）', hbUnknown.status === 404, `status=${hbUnknown.status}`);

  const ids = instanceId === fakeId ? [instanceId] : [instanceId, fakeId];
  for (const id of ids) {
    // eslint-disable-next-line no-await-in-loop
    const d = await call('POST', `/instances/${id}/deregister`, { body: { register_key: REGISTER_KEY } });
    if (d.status !== 200) bad(`deregister ${id}`, `status=${d.status}`);
  }
  ok('10. deregister', ids.join(', '));

  const afterDead = await call('GET', `/instances/${instanceId}`, { token: a.token });
  check('11. 注销后取实例 → 410', afterDead.status === 410, `status=${afterDead.status} ${afterDead.data && afterDead.data.error}`);

  const debug = await call('GET', `/instances?key=${encodeURIComponent(REGISTER_KEY)}`);
  check('12. 调试目录可读', debug.status === 200 && Array.isArray(debug.data.instances), `status=${debug.status}`);
}

main()
  .catch((err) => {
    failed += 1;
    console.error(`\n  [FAIL] 未捕获异常：${err.message}\n`);
  })
  .finally(() => {
    console.log(`\n通过 ${passed} 项，失败 ${failed} 项\n`);
    // 不用 process.exit：带未完成的 keep-alive socket 直接退出会在部分 Node 版本上触发 libuv 断言
    process.exitCode = failed === 0 ? 0 : 1;
  });
