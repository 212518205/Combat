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
