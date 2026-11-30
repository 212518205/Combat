# Kitsune

基于 **Unreal Engine 5.6 + C++** 的动作 RPG 项目。

用一套真实可跑的代码，把 GAS 能力框架、数据驱动的 MVVM UI、组件化背包与存档、账号体系与联机准入按生产级的标准实现一遍。

| 引擎 | 语言 | 形态 | 许可 |
|---|---|---|---|
| UE 5.6 | C++ / 蓝图 | 单机 + 专用服务器联机 | MIT |

---

## 1. 项目概览

第三人称近战动作 RPG：在可交互的场景里战斗、拾取、成长；账号与进度跟着人走，世界由独立的世界进程承载。

**玩法与系统**

- **战斗**：锁定与切换目标、普通攻击与挥砍判定、蓄力 / 引导 / 开关 / 瞬发 / 事件 / 被动六类技能、冷却与消耗、受击反馈
- **属性**：生命、体力、精力、攻击力、精气、韧性、护盾，伤害走 GameplayEffect 与自定义 ExecCalc
- **背包**：拾取、堆叠、使用、分类格子解锁与花费，服务端权威增删、客户端增量刷新
- **交互**：可交互物品与 NPC、范围扫描与提示、交互条目列表
- **AI**：行为树驱动的敌人，与玩家共用同一套能力与属性
- **账号**：注册、登录、会话恢复、进入世界后的二次认证
- **联机**：专用服务器承载世界，按账号加载存档，支持 Listen 调试
- **UI**：主菜单 / HUD / 背包 / 设置 / 确认框，全部通过 MVVM 绑定

**工程特点**

- 能力系统按「终止语义」分层，新增一种玩法只需挑一个父类，不必改动 UI
- ViewModel 由世界级子系统托管，随宿主销毁，跨图不残留
- 客户端、账号服务、世界进程三者解耦，可分别部署与调试
- 游戏逻辑只读数据、只发事件，不反向驱动 UI

---

## 2. 架构

### 2.1 三个进程，各管一件事

| 进程 | 位置 | 职责 |
|---|---|---|
| **客户端** | 玩家机器 | 输入、表现、UI；不持有权威状态 |
| **AuthService** | `Server/`，云或开发机 | 账号的唯一真相源；登录、签发与校验 token |
| **世界进程** | DS / Listen Server | 跑地图、跑 AI、同步状态；目标是无状态的 |

### 2.2 登录 ≠ 认证

| | 登录 | 认证 |
|---|---|---|
| 谁发起 | 客户端 → AuthService | 客户端 → 世界进程 |
| 协议 | HTTP/JSON | UE Server RPC |
| 凭证 | 邮箱 + 密码 | access token |
| 产出 | token + account_id（客户端） | `PlayerState::PlayerUID`（服务端权威） |
| 时机 | 进游戏前 | 进入世界后 |

世界进程从不采信客户端自称的身份：它只接受 token，自己回源 `/me` 换取 account_id。角色权限、存档归属、实例票据，全部以服务端那份 UID 为准。

### 2.3 三种世界形态，一套代码

| 形态 | 承载 | 地图 |
|---|---|---|
| 前端 | 客户端本地（Standalone） | `Start.umap` |
| 个人世界 | 一台 DS，只服务一个账号 | `TestPawn.umap` |
| 公共世界 | 一台 DS，服务多人 | `TestPawn.umap` |

三种形态复用同一套角色与 UI 实现，靠 NetMode 与权限分支区分行为，而不是维护三份代码。

### 2.4 持久化分三张账

| 账 | 例子 | 归属 |
|---|---|---|
| 世界实例状态 | 门开没开、BOSS 死没死 | 随实例销毁而消失 |
| 账号数据 | 背包、属性、解锁进度 | 跟账号走，跨世界携带 |
| 共享内容 | 公共区掉落、世界事件 | 全局，与账号无关 |

分清这三张账，才能同时做到「换世界不丢背包」和「重进世界不继承上一局的门锁状态」。

---

## 3. 核心模块

### 3.1 GAS 能力分层

`UKitsuneGameplayAbility` 是唯一基类，承载所有能力共用的一切：UI 数据（图标 / 键位图标 / 显示名 / 优先级 / 冷却 Tag）、`AbilityTypeTag`、玩家与战斗组件的便捷访问、伤害 `GameplayEffectSpec` 构造、MotionWarping。

在此之上按**终止语义**（谁负责结束、花费与冷却何时结算）分支，而不是按玩法分支：

| 父类 | 触发源 | 花费 / 冷却 | 谁负责 End | 蓝图钩子 |
|---|---|---|---|---|
| `KitsuneInstantAbility` | 输入 / 代码 | 激活时结算 | 框架写死（契约：无异步） | `OnInstantExecute` |
| `KitsuneInputAbility` | 输入 | 派生自决 | 派生（蒙太奇 Task 三回调） | `OnPressed` / `OnReleased` |
| `KitsuneChargedAbility` | 输入 | 松手且达标才结算 | 框架 | `K2_OnChargeBegin` / `K2_OnCharged` / `K2_OnChargeCancelled` |
| `KitsuneChanneledAbility` | 输入 | 按下即结算 | 框架（松手时） | `K2_OnChannelBegin` / `K2_OnChannelEnd` |
| `KitsuneToggleAbility` | 输入 | 首次按下结算 | 框架（再按一次） | `K2_OnToggleOn` / `K2_OnToggleOff` |
| `KitsuneEventAbility` | `AbilityTriggers` / `SendGameplayEvent` | 激活时结算 | 派生 | 引擎自带 `ActivateAbilityFromEvent` |
| `KitsunePassiveAbility` | 授予时 | 无 | 永不结束 | — |

UI 侧不用 `IsA` 判断能力类型，一律读 `AbilityTypeTag`；新增一种玩法只需要挑一个语义父类，不必动 UI。

**钩子规则**：C++ 侧是普通 `virtual On*`，蓝图侧是 `K2_On*`（`BlueprintImplementableEvent`，可选实现但永远会被调用）。蓝图因此不需要 `Call Parent`，也不会出现「重写了却忘了调父级」。

### 3.2 ASC 与输入路由

`UKitsuneAbilitySystemComponent` 把输入事件映射到能力实例：

```
InputTag 按下 → 未激活 → TryActivateAbility
              → 已激活 → AbilitySpecInputPressed   （支撑蓄力 / 引导 / 开关）
InputTag 松开 → 已激活 → AbilitySpecInputReleased  （支撑「松手结算」）
```

能力增删只广播 `OnAbilityNumChanged`，由 ViewModel 订阅后重建技能栏，ASC 对 UI 类型零依赖。

### 3.3 数据驱动 UI（MVVM）

- **`UViewModelWorldSubsystem`**：ViewModel 的持有者与生命周期边界。`Get<T>(Owner, Context, Callback)` 在 UI 真正用到时才创建；数据源未就绪则挂起回调，等宿主广播就绪后统一触发；宿主销毁即回收，避免跨图残留。
- **`UViewModelBase`**：三段式契约 —— `CanCreateFor(FViewModelHostInfo)` 决定能否创建、`ResolveSource()` 找数据源、`OnBind` / `OnSync` / `OnSourceLost` 处理绑定与失效。
- **派生 ViewModel**：`ASCViewModel`、`CombatViewModel`、`InventoryViewModel`、`InteractionViewModel`，各自只暴露 UI 需要的镜像数据与委托。
- **`UUIManagerSubsystem`**：Widget 栈与主布局管理（压栈 / 弹栈 / 确认框 / 输入模式），DS 上不创建。
- **`UListDataObject*`**：把任意数据源抽象为可被 `CommonListView` 绑定的列表项，按键重映射、设置项、背包格子共用一套。

### 3.4 背包与物品

| 层 | 类 | 职责 |
|---|---|---|
| 数据 | `UInventoryItemDefinition` | 静态定义，用 `Instanced` 的 Trait 组合能力：Display / Stack / Interact / Use / Trade |
| 实例 | `UInventoryItemInstance` | 运行时实例：堆叠数、`EInventoryItemFeature` 位掩码、可序列化 |
| 容器 | `UInventoryComponent` | `FInventoryArray` FastArray 复制、服务端 `AddItem` / `UnlockCategorySlots`、分类容量与解锁花费、实现 `ISavableInterface` |
| 展示 | `FInventoryCategoryConfig` | 分类名、初始解锁格数、单次解锁数、花费、排序 |

复制走注册子对象（`AddReplicatedSubObject`），客户端在 `PostReplicatedAdd` 里增量广播给 UI，不做整表重建。

### 3.5 交互、战斗与阵营

- **交互**：`IPawnInteractInterface` 定契约，`UInteractionComponent` 负责扫描与转发，`AItemBase` / `AInteractableItem` 为场景物基类，UI 侧由 `ListEntryInteract` 呈现条目。
- **战斗**：`UKitsuneCombatComponent` 为基类，玩家与敌人各自派生；武器由 `AWeaponBase` + DataAsset 配置，换武器通过 `OnCurrentWeaponChanged` 广播。
- **阵营**：`UDataAssetFactionMatrix` 配置阵营矩阵，`UKitsuneFactionSubsystem` 在服务端加载后分发，判敌统一读矩阵。

### 3.6 AI

`AKitsuneAIController` 搭载行为树，`BTTask_*` 负责执行、`Service/*` 负责持续提供决策信息，节点之间不共享状态，可单独复用。

### 3.7 存档

`UKitsuneSaveSubsystem` 统一读写：

- 玩家数据按 UID 分槽（`KitsuneSave_{uid}`），全局数据走 `KitsuneSave_Global`
- 业务对象实现 `ISavableInterface` 即可接入，注册时自动绑定存档上下文
- `EnsureLoadedForPlayer` 按 (UID, 目标) 幂等加载，重复调用不会重复灌数据
- 注销时按对象反查上下文并落盘，不依赖调用方还能拿到 UID
- 存档带 `SaveVersion`，字段调整靠版本号迁移

---

## 4. 目录结构

```
Kitsune/
├── Config/                     # 默认地图、GameMode、输入、碰撞通道、GameplayTag
├── Content/BluePrints/         # 能力、角色、UI、地图、输入配置
├── Source/Kitsune/
│   ├── Public|Private/
│   │   ├── AbilitySystem/      # 能力基类 + 7 个语义父类、AttributeSet、ExecCalc
│   │   ├── Actor/              # ItemBase / Interactable / Weapon / EffectActor
│   │   ├── AI/                 # AIController、BTTask、Service
│   │   ├── AsyncAction/        # 异步蓝图节点（冷却监听、软引用 UI 压栈等）
│   │   ├── Characters/         # 角色基类、AnimInstance、角色数据资产
│   │   ├── CommonTypes/        # 跨层枚举与结构体
│   │   ├── Component/          # ExtensionComponent / Combat / Interaction / WidgetComponent
│   │   ├── FunctionLibrary/    # 蓝图函数库
│   │   ├── Game/               # GameMode / GameState / PlayerState / GameInstance / 存档 / Subsystem
│   │   ├── GameplayTag/        # 原生 GameplayTag 声明
│   │   ├── GameSettings/       # 开发者设置项
│   │   ├── Input/              # Enhanced Input 配置
│   │   ├── Interfaces/         # Lockable / PawnCombat / PawnInteract / Savable
│   │   ├── Inventory/          # Definition / Instance / Trait / Component
│   │   ├── Player/             # PlayerController
│   │   ├── UI/                 # ViewModel / Widget / DataObjects / HUD / Interact
│   │   └── UISettings/
│   ├── UIManagerSubsystem.*    # Widget 栈与主布局管理
│   └── Kitsune.Build.cs
└── Server/                     # AuthService（Node + Express）
    ├── src/                    # app / auth / db / middleware / config
    ├── scripts/smoke-test.ps1
    └── data/db.json            # 运行时生成，已忽略
```

---

## 5. 快速开始

### 5.1 环境

- **引擎**：Unreal Engine 5.6
- **插件**（随工程启用）：GameplayAbilities、CommonUI、MotionWarping、ModelingToolsEditorMode、SwitchLanguage、FlatNodes
- **IDE**：Visual Studio 2022 或 Rider for Unreal
- **服务端**：Node.js ≥ 18

### 5.2 编译与启动

```bash
git clone https://github.com/212518205/Combat.git
```

用 UE 5.6 打开 `Kitsune.uproject`，提示编译 C++ 模块时确认即可。默认启动关卡为 `Start`，默认 GameMode 为 `BP_KitsuneGameModeBase`（见 `Config/DefaultEngine.ini`）。

想直接体验战斗与背包，打开 `Content/BluePrints/Maps/TestPawn`。

### 5.3 起 AuthService

```bash
cd Server
npm install
npm start          # 监听 0.0.0.0:8080
npm run smoke      # 另开终端自测
```

接口、错误码、配置项与故障排查见 [`Server/README.md`](Server/README.md)。

> **地址配置**：`UKitsuneAuthSubsystem::BaseURL` 硬编码为 `http://192.168.2.101:8080`（`KitsuneAuthSubsystem.h:59`）。换机器联调时改这一行；DS 与 Node 不在同一台机器时，DS 那台也必须能访问这个地址。

### 5.4 联机：起 DS 再连进去

```powershell
& "<UE_5.6>\Engine\Binaries\Win64\UnrealEditor.exe" "<项目路径>\Kitsune.uproject" /Game/BluePrints/Maps/TestPawn -server -log -port=7777 -t.MaxFPS=30
```

客户端 PIE 起一个，控制台执行 `open 127.0.0.1:7777`。认证与存档正常时，DS 日志会打印：

```
[Auth] ... 认证成功 uid=3
[Load] uid=3 targets=1 save=1 savedItems=29
[Load] uid=3 target=InventoryComponent
```

这里用编辑器二进制加 `-server` 参数即可，仓库目前只提供 Game 与 Editor 两个 Target，独立 server 打包留到部署阶段。

### 5.5 常见问题

| 现象 | 原因 / 处理 |
|---|---|
| 客户端一直 connecting | 防火墙拦了 UDP 7777，手动放行一次 |
| `Address already in use` | 端口被占，换 `-port=7780` |
| 看 DS 日志找不到内容 | 编辑器和 DS 共用日志路径，后启动的会被改名成 `Saved/Logs/Kitsune-backup-*.log` |
| 改代码后 DS 行为没变 | 需重启 DS（含 Live Coding），否则 checksum 不一致，握手被拒 |
| DS 长时间运行后停止响应 | 重启 DS；世界状态会跨连接保留 |
| 登录后 PlayerUID 一直是 0 | `BaseURL` 不通，或 DS 所在机器访问不到 AuthService |

---

## 6. 开发约定

- **身份只在服务端确立**：客户端交给服务端的只有 token，account_id 由服务端回源换取。
- **世界实例状态不写进玩家存档**：两者生命周期不同。
- **UI 不反向驱动逻辑**：组件广播事件，ViewModel 订阅并维护镜像数据，Widget 只读 ViewModel。
- **认证与存档都要求幂等**：同一次进入可能触发多次 UID 变更与加载请求，重复调用不能出问题。
- **蓝图零 `Call Parent`**：C++ 用 `virtual On*`，蓝图用 `K2_On*`，两边互不干扰。

---

## 7. 许可证

MIT。允许自由使用、复制、修改、合并、发布，唯一要求是保留原作者的版权与许可声明。详见 [LICENSE](LICENSE)。

有问题或建议欢迎提 Issue / PR。
