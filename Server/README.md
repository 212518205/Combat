# Kitsune Server

Kitsune 的**中央服务**。一个独立的 Node 进程，负责「账号 + 登录」，后续会长成房间目录 / 聊天 / 排行 / 好友。

## 它是什么 / 不是什么

| 是 | 不是 |
|---|---|
| 常驻的 HTTP 服务（`node src/index.js`） | 不是 UE 服务器，不跑地图、不跑 AI、不同步位置 |
| 账号的唯一真相源 | 不是游戏客户端的一部分，不编进 UE 包里 |
| 世界进程（DS/Listen）用来校验玩家身份的地方 | 不是游戏流量中继，玩家之间直连 |

一句话：**它管"你是谁、你在哪个房、你什么成绩"；UE 世界进程管"这个世界里发生了什么"。**

## 快速开始

```bash
cd Server
npm install
npm start
```

看到这个就算起来了：

```
  Kitsune Server
  listening : http://0.0.0.0:8080
  health    : GET /health
  db file   : ...\Server\data\db.json
```

另开一个终端自测：

```bash
npm run smoke
```

跑完 8 项全 OK，说明服务端就绪，可以去写 UE 的 `UKitsuneAuthSubsystem` 了。

## 接口

| 方法 | 路径 | 请求体 | 响应 |
|---|---|---|---|
| GET | `/health` | — | `{ok, service, time}` |
| POST | `/auth/register` | `{email, password, display_name?}` | `{account_id}` |
| POST | `/auth/login` | `{email, password}` | `{account_id, display_name, access_token, refresh_token, expires_in}` |
| POST | `/auth/refresh` | `{refresh_token}` | `{access_token, expires_in}` |
| POST | `/auth/logout` | `{refresh_token}` | `{ok}` |
| GET | `/me` | Header `Authorization: Bearer <access_token>` | `{account_id, email, display_name}` |

错误统一 `{error: "code"}`：

| code | HTTP | 含义 |
|---|---|---|
| `invalid_email` | 400 | 邮箱格式不对 |
| `password_too_short` | 400 | 密码少于 6 位 |
| `display_name_too_long` | 400 | 昵称超过 24 字符 |
| `bad_json_body` | 400 | 请求体不是合法 JSON |
| `bad_credentials` | 401 | 邮箱或密码错（不区分，防枚举） |
| `missing_token` / `bad_token` / `token_expired` | 401 | token 缺失/无效/过期 |
| `refresh_revoked` | 401 | refresh token 已被登出撤销 |
| `email_exists` | 409 | 邮箱已注册 |
| `too_many_requests` | 429 | 限流（默认 20 次/分钟/接口） |

## UE 侧对接点

| UE 要做的 | 打哪个接口 |
|---|---|
| 登录 / 注册 UI | `/auth/register`、`/auth/login` |
| 启动时静默登录 | `/auth/refresh`（用本地存的 `refresh_token`） |
| 客户端拿到自己的身份 | `/me` |
| 世界进程（DS/Listen）校验连进来的玩家 | `/me`（用玩家提供的 access_token） |

客户端 `BaseUrl` 默认写 `http://127.0.0.1:8080`；局域网联机时改成开发机的内网 IP，例如 `http://192.168.1.10:8080`。

## 实例分配接口（P2）

Node 除了账号，还负责实例目录：谁来起 DS、玩家进哪台、票据怎么签。完整契约与 DS 侧任务见本地 `Docs/Design/P2-Instance-Allocation-Guide.md`。

```
客户端 POST /instances/enter  ── 202 ──► 每 1s GET /instances/:id（最多 10s）
                              ── 200 ──► address + port + ticket
                                          └─ ClientTravel("address:port?ticket=...")
DS 启动后 POST /instances/register → 每 5s POST /instances/:id/heartbeat
```

| 方法 | 路径 | 调用方 | 凭证 | 成功 |
|---|---|---|---|---|
| POST | `/instances/register` | DS | body `register_key` | `200 {instance_id, sign_key, heartbeat_interval, ticket_ttl}` |
| POST | `/instances/:id/heartbeat` | DS | — | `200 {ok, action:"none"}` |
| POST | `/instances/:id/deregister` | DS | body `register_key` | `200 {ok}` |
| POST | `/instances/enter` | Client | Bearer access_token | `200` 可用 / `202` 等待 |
| GET | `/instances/:id` | Client | Bearer access_token | `200 {state, address, port, ticket, expires_in}` |
| GET | `/instances?key=<register_key>` | 调试 | query key | 全目录（不含 sign_key） |

几个容易踩的点：

- `register` 返回 **409 duplicate** 时仍带 `instance_id` 与 `sign_key`，且与原实例相同——DS 按成功处理，不要退出。
- 心跳拿到 **404** 说明 Node 不认识这台 DS（Node 重启过），DS 应主动退出；看门狗连续 15s 收不到心跳会把实例标 `dead`，此后心跳也是 404。
- 同一账号重复 `enter` 返回同一个实例（断线重连靠这条），但每次 `GET` 都会重新签票。
- 票据是 `base64url(payload).base64url(HMAC-SHA1(sign_key, payload))`，payload 形如 `{"sub":4,"inst":"inst_7f3a91","role":"owner","exp":...,"jti":"..."}`，有效期 300s。DS 只验不签。
- 这些接口**不挂 20 次/分钟限流**：心跳和轮询本来就会超过。

### 让 Node 通知某台机器起 DS

机器列表在 `config/hosts.json`（可用 `HOSTS_FILE` 覆盖）：

```json
{
  "max_instances": 1,
  "hosts": [
    { "id": "h1", "address": "192.168.1.20", "agent_port": 9100,
      "mode": "remote", "token": "换一个随机串", "port_range": [7778, 7788] }
  ]
}
```

`mode` 两种：

- `local` —— Node 自己 `spawn` 编辑器进程，需要在 host 里配 `spawn.editor` / `spawn.project`，适合开发机同机调试。
- `remote` —— Node `POST http://<address>:<agent_port>/provision`，由那台机器上的 agent 起进程。**跨机器就用这个。**

DS 机上起 agent（Node ≥ 18）：

```bash
cd Server
npm run agent
```

agent 配置在 `ds-agent/agent.config.json`（`AGENT_CONFIG` 可覆盖）：编辑器路径、工程路径、端口区间、token、日志目录。接口：

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/health` | agent 是否活着、当前起了几台 |
| POST | `/provision` | `{map, port_range?}`，带 `x-agent-token`，立刻返回 `{port, pid}` |
| GET | `/children` | 已起进程列表 |
| POST | `/shutdown` | `{port}` 停掉指定进程 |

**agent 不判断 DS 是否起来**——它只负责把进程拉起并返回。真正算数的是 DS 自己 `register`；`pending` 超过 60s 没注册会被看门狗标 `dead`。

自测（不需要真的 UE）：

```bash
npm run smoke:instances    # 15+ 项：注册幂等 / enter / 票据验签 / 权限 / 心跳 / 注销
```

也可以用 `BASE_URL=http://127.0.0.1:8090 npm run smoke:instances` 测另一个端口。

## 配置

全部在 `src/config.js`，也可用环境变量覆盖：

| 环境变量 | 默认 | 说明 |
|---|---|---|
| `PORT` | `8080` | 监听端口 |
| `HOST` | `0.0.0.0` | 监听地址（局域网需要 0.0.0.0） |
| `JWT_SECRET` | `dev-secret-change-me` | **上线必须换** |
| `DATA_DIR` | `Server/data` | db.json / instances.json / DS 日志的位置 |
| `REGISTER_KEY` | `dev-register-key` | DS 注册的部署密钥，**上线必须换** |
| `HOSTS_FILE` | `Server/config/hosts.json` | DS 机列表 |
| `HEARTBEAT_MISS_MS` | `15000` | 多久没心跳判死（测试可调短） |
| `PENDING_TIMEOUT_MS` | `60000` | provision 后多久没注册判死 |

```powershell
# PowerShell
$env:JWT_SECRET = "换成你自己的长随机串"
npm start
```

## 数据与安全

- 账号存在 `Server/data/db.json`，首次启动自动创建；**已被 .gitignore 忽略**，不要提交。
- 密码用 `bcrypt` 哈希，永不明文、永不返回给客户端。
- 写入是「写 .tmp 再 rename」的原子替换，进程被强杀不会写坏文件；若文件损坏会先备份成 `db.json.corrupt.<时间戳>` 再重建。
- **已知限制（Demo 阶段可接受）**：
  - 单进程内存 + 全量 JSON 读写，适合几百账号量级，不适合高并发；
  - 没有邮箱验证邮件，`email_verified` 字段已预留；
  - 没有 IP 封禁、没有验证码，只有基础限流；
  - HTTP 明文，公网部署请加反向代理上 HTTPS。

## 和 `VerifyServer` 的区别

之前那份 `VerifyServer`（gRPC + Redis + 163 SMTP 验证码）不适合这里：

| | VerifyServer | 本服务 |
|---|---|---|
| 协议 | gRPC | **HTTP/JSON**（UE 用 `FHttpModule` 直接调） |
| 存储 | Redis + MySQL | JSON 文件（零编译依赖） |
| 用途 | 只有邮箱验证码 | 账号 + 登录 + 会话，后续扩房间/聊天/排行 |
| UE 接入成本 | 要 gRPC 客户端插件 | 无额外依赖 |

真想加"邮箱验证码登录"时，把 `nodemailer` + SMTP 配置搬过来即可，`email_verified` 字段已经留好。

## 后续扩展位置

`src/app.js` 里已标好挂载点：

```
P1  app.use('/account-data', ...)  存档归中央（DS 无状态）
P2  WebSocket upgrade（index.js）  聊天 / 路牌 / 在线状态
P3  app.use('/leaderboard', ...)   排行上报 / 查询
P4  app.use('/friends', ...)       好友关系
```

实例分配已落地在 `src/instances/`（store / ticket / router / provision / watchdog）与 `ds-agent/`。

数据层保持"只换 `db.js`"的原则：路由层不直接碰文件。

## 常见故障

| 现象 | 原因 |
|---|---|
| `EADDRINUSE` | 8080 被占用，改 `PORT` 或关掉旧进程 |
| UE 端 `network_error` | 服务没起 / 防火墙 / `BaseUrl` 写成了 `localhost`（改 `127.0.0.1`） |
| UE 端 401 | token 没放进 `Authorization` 头，或用了 refresh 当 access |
| 局域网其他机器连不上 | `HOST` 不是 `0.0.0.0`，或 Windows 防火墙未放行 8080 |
| `db.json` 变成 `.corrupt.*` | 文件被手工改坏；删掉后重启会自动重建（账号会丢） |
