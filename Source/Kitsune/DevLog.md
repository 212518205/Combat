#### DevLog - 2026.12.04

##### *本次完成*

1. 跨世界 UI
   - PrimaryLayout 改为进程级，Outer 用 GameInstance
   - HUD 里创建并幂等注册
   - 修复换图后 UI 全失
   - ClearStack 改为真正清空
   - 换图清理 Frontend / Hud / GameMenu / Modal

2. 加载与过渡
   - 加载画面 WBP_LoadScreen
   - 过渡界面 WBP_TransformScreen、WBP_TransformProgress
   - 进度条控件 UKitsuneProgressBar

3. 会话
   - Session 增加阶段枚举与广播
   - 错误码透传，中文统一走 ErrorToUser

4. DS
   - 心跳连续 3 个间隔失败主动退出

5. 资源
   - 导入 GeunjeongjeonComplex 地图包
   - DS 默认地图改为 Demo_Geunjeongjeon

##### 遇到问题

1. 换图后 UI 全失
   - AddToViewport 默认会在旧世界清理时移除控件
   - layout 是进程级，被当成旧世界的控件一起摘掉
   - 改用 AddWidget，关闭 bAutoRemoveOnWorldRemoved

2. 进度条文本控件
   - TextBlock_Base 是可选绑定，却有三处直接解引用

3. 其他待清
   - KitsuneHUD 末尾 UIManager 未判空
   - UIManagerSubsystem 的 check 建议降级
   - 蓝图里还留着 PrintString

##### 下次计划

1. A2 / A3 过渡层
   - 背景图 + 不透明过渡层
   - 由阶段枚举驱动显隐
   - 落地后折叠，15s 兜底

2. 按钮转圈
   - 登录 / 注册转圈
   - 开始游戏后按阶段切过渡界面

3. 地址统一
   - BaseURL 与 ControlPlaneURL 两套并存

---


#### DevLog - 2026.12.06 00:03

##### *本次完成*
- 

##### 遇到问题
- LocalMenu和MainHUD放到不同栈后，LocalMenu Deactive后，没有父级配置可以应用，MainHUD没有自动激活，导致鼠标无法隐藏，游戏接收不到输入

  解决办法：将PrimaryLayout改为了ActivableWidget子类，依靠CommonUI往哥父级依次寻找的特性激活输入配置

##### 下次计划
- 

---

#### DevLog - 2026.12.08

##### *本次完成*
- 装备武器后镜头不能控制转向、侧移消失：CharacterProperties 只在 authority 应用且不是复制属性；改用 EKitsuneRotationMode 枚举，初始/武器配置改为复制下发，客户端 OnRep 应用
- 闪避八方向：服务端 GetLastInputVector 恒为 0，改用 Get Current Acceleration（服务端由 MoveAutonomous 写入）
- ASC 补齐 ServerSetInputPressed / ServerSetInputReleased 转发，需要双端语义的能力开 bReplicateInputDirectly
- 标签工具改为 loose + replicated 成对写入

##### 遇到问题
- OnPressed/OnReleased 只在收到输入的一端触发，在里面播根运动蒙太奇会被位置校正拉回；权威逻辑一律放 ActivateAbility

##### 下次计划
- 跑 / 超跑、闪避无敌窗 GE、初始与武器 DA 重填 RotationMode

---
