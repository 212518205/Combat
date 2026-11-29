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
};
