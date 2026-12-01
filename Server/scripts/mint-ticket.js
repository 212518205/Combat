/* eslint-disable no-console */
const ticket = require('../src/instances/ticket');

/**
 * 手工签一张入场票据，给 DS 侧调试用。
 *
 * 用途：在不跑通「进入我的世界」整条链之前，先单独验证 UE 的验票逻辑。
 *
 *   1) 冒充一台 DS 注册，拿到 instance_id 与 sign_key：
 *      curl -X POST http://127.0.0.1:8080/instances/register \
 *        -H "content-type: application/json" \
 *        -d "{\"register_key\":\"dev-register-key\",\"port\":7777,\"capacity\":4}"
 *
 *   2) 用上一步的值签票：
 *      node scripts/mint-ticket.js --inst inst_7f3a91 --key <sign_key> --sub 1
 *
 *   3) 客户端控制台直接连：
 *      open 127.0.0.1:7777?ticket=<打印出来的 ticket>
 *
 * 这样 DS 的 Login / PreLogin 能独立验收：票对了放行，改一个字符就该被拒。
 */

function parseArgs(argv) {
  const args = {};
  for (let i = 0; i < argv.length; i += 1) {
    const key = argv[i];
    if (!key.startsWith('--')) continue;
    const name = key.slice(2);
    const value = argv[i + 1] && !argv[i + 1].startsWith('--') ? argv[++i] : 'true';
    args[name] = value;
  }
  return args;
}

const args = parseArgs(process.argv.slice(2));

const instanceId = args.inst || process.env.INSTANCE_ID;
const signKey = args.key || process.env.SIGN_KEY;
const sub = Number(args.sub || 1);
const role = args.role === 'guest' ? 'guest' : 'owner';
const ttl = Number(args.ttl) > 0 ? Number(args.ttl) : undefined;
const host = args.host || '127.0.0.1:7777';

if (!instanceId || !signKey) {
  console.error(`
用法：
  node scripts/mint-ticket.js --inst <instance_id> --key <sign_key> [--sub 1] [--role owner] [--ttl 300] [--host 127.0.0.1:7777]

也可以走环境变量：INSTANCE_ID / SIGN_KEY
`);
  process.exit(1);
}

const signed = ticket.sign({ instance_id: instanceId, sign_key: signKey }, sub, role, ttl);
const address = `${host}?ticket=${signed.ticket}`;

console.log('');
console.log(`  instance : ${instanceId}`);
console.log(`  subject  : ${sub} (${role})`);
console.log(`  expires  : ${new Date(signed.exp * 1000).toLocaleString()}  (${signed.ttl}s)`);
console.log(`  payload  : ${JSON.stringify(signed.payload)}`);
console.log('');
console.log(`  ticket   : ${signed.ticket}`);
console.log('');
console.log(`  客户端控制台：`);
console.log(`  open ${address}`);
console.log('');
console.log('  自检（应 true）：');
console.log(`  node -e "console.log(require('./src/instances/ticket').verify('${signed.ticket}','${signKey}').ok)"`);
console.log('');
