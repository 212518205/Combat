const path = require('path');

/**
 * 所有可调参数集中在这里。
 * 生产环境用环境变量覆盖，不要改代码。
 */
module.exports = {
  // 监听端口。UE 客户端的 BaseUrl 必须与此一致。
  port: Number(process.env.PORT || 8080),

  // 监听地址。0.0.0.0 表示局域网内其他机器也能连（联机调试需要）。
  host: process.env.HOST || '0.0.0.0',

  // JWT 签名密钥。**上线前必须换掉**，否则别人可以伪造 token。
  jwtSecret: process.env.JWT_SECRET || 'dev-secret-change-me',

  // access_token 有效期（秒）。短一点没关系，客户端会自动刷新。
  accessTtlSec: 30 * 60,

  // refresh_token 有效期（秒）。默认 30 天。
  refreshTtlSec: 30 * 24 * 60 * 60,

  // 密码哈希强度。10 在个人机上大约 50~100ms，够用且不至于卡。
  bcryptRounds: 10,

  // 数据目录（db.json 所在）。默认在 Server/data/ 下。
  dataDir: process.env.DATA_DIR || path.join(__dirname, '..', 'data'),

  // 单接口限流：windowMs 毫秒内最多 max 次
  rateLimit: {
    windowMs: 60 * 1000,
    max: 20,
  },

  // ---------------- P2 实例分配 ----------------
  instances: {
    // DS 注册时用的部署密钥。DS 侧配置里的 RegisterKey 必须与这里一致。
    registerKey: process.env.REGISTER_KEY || 'dev-register-key',

    // 票据有效期（秒）。DS 只检查 exp，不需要回源。
    ticketTtlSec: 300,

    // DS 心跳间隔（秒）。注册时下发给 DS。
    heartbeatIntervalSec: 5,

    // 连续多久没心跳就判死（毫秒）。
    // 不用「3 个间隔」：DS 的心跳发在游戏线程上（FTSTicker），启动期第 0 帧
    // 和资产流送都可能一卡十几秒，15s 会误杀正在启动的 DS。60s 是给卡帧留的余量，
    // 不是根因修复——真正的修法是 DS 在「世界就绪」之后才注册。
    heartbeatMissMs: Number(process.env.HEARTBEAT_MISS_MS || 60 * 1000),

    // provision 下发后多久没注册回来就判死（毫秒）。
    pendingTimeoutMs: Number(process.env.PENDING_TIMEOUT_MS || 60 * 1000),

    // 客户端轮询建议间隔（毫秒），随 202 一起返回。
    pollAfterMs: 1000,

    // 没指定地图时用哪张。
    defaultMap: 'Demo_Geunjeongjeon',

    // DS 机列表。改这个文件就能加机器，Node 代码不用动。
    hostsFile: process.env.HOSTS_FILE || path.join(__dirname, '..', 'config', 'hosts.json'),
  },
};
