// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayTag/KitsuneGameplayTag.h"


namespace KitsuneGameplayTags
{
	/***  Ability：技能分类   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Type_Skill, "Ability.Type.Skill", "技能类型：普通技能");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ability_Type_Hidden, "Ability.Type.Hidden", "技能类型：隐藏技能（不参与能力通知）");

	/***  Message：通用消息   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Message_LiangYiPaste, "Message.LiangYiPaste", "消息：LiangYiPaste");

	/***  UI：堆栈与界面   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_WidgetStack_ModalStack, "UI.WidgetStack.ModalStack", "UI 堆栈：弹窗层");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_WidgetStack_GameMenu, "UI.WidgetStack.GameMenu", "UI 堆栈：游戏菜单层");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_WidgetStack_HudStack, "UI.WidgetStack.HudStack", "UI 堆栈：HUD 层");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_WidgetStack_FrontendStack, "UI.WidgetStack.FrontendStack", "UI 堆栈：前端层");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_PressAnyKeyScreen, "UI.Widget.PressAnyKeyScreen", "界面：按键开始");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_LoginScreen, "UI.Widget.LoginScreen", "界面：登录");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_MainMenuScreen, "UI.Widget.MainMenuScreen", "界面：主菜单");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_OptionsScreen, "UI.Widget.OptionsScreen", "界面：设置");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_ConfirmScreen, "UI.Widget.ConfirmScreen", "界面：确认弹窗");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_MainHudScreen, "UI.Widget.MainHudScreen", "界面：主 HUD");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_LocalMenuScreen, "UI.Widget.LocalMenuScreen", "界面：本地菜单");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_Widget_BackpackScreen, "UI.Widget.BackpackScreen", "界面：背包");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_ListEntryPurpose_Interact, "UI.ListEntryPurpose.Interact", "列表项用途：交互（未使用，保留备用）");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_ListEntryPurpose_Back, "UI.ListEntryPurpose.Back", "列表项用途：返回（未使用，保留备用）");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_ListEntryPurpose_Chat, "UI.ListEntryPurpose.Chat", "列表项用途：聊天（未使用，保留备用）");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_CategoryDisplay_Inventory_Item, "UI.CategoryDisplay.Inventory.Item", "分类展示：背包物品");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(UI_CategoryDisplay_Menu, "UI.CategoryDisplay.Menu", "分类展示：菜单（未使用，保留备用）");

	/***  InputTag：输入（动作语义，按键见 IA/IMC）   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Move, "InputTag.Move", "输入：移动");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Look, "InputTag.Look", "输入：视角");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Jump, "InputTag.Jump", "输入：跳跃");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Sprint, "InputTag.Sprint", "非战斗时加速开关");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_SuperSprint, "InputTag.SuperSprint", "长按飞檐走壁");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Dodge, "InputTag.Dodge", "战斗时闪避");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_WeaponAbility_Light, "InputTag.WeaponAbility.Light", "武器技能：轻击");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_WeaponAbility_Heavy, "InputTag.WeaponAbility.Heavy", "武器技能：重击");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_WeaponAbility_Primary, "InputTag.WeaponAbility.Primary", "武器技能：技能一");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_WeaponAbility_Secondary, "InputTag.WeaponAbility.Secondary", "武器技能：技能二");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_WeaponAbility_Equip, "InputTag.WeaponAbility.Equip", "武器技能：拔剑（未持剑时可用，与攻击技能互斥）");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_WeaponAbility_Unequip, "InputTag.WeaponAbility.Unequip", "武器技能：收剑");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_ToggleBackPack, "InputTag.ToggleBackPack", "背包开关");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_ToggleSetting, "InputTag.ToggleSetting", "用户设置开关");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_Interact, "InputTag.Interact", "输入：交互");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_ToggleMouseMode, "InputTag.ToggleMouseMode", "输入：切换鼠标模式");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(InputTag_LockOrSwitchTarget, "InputTag.LockOrSwitchTarget", "输入：锁定/切换目标");

	/***  Item：物品与武器身份   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Weapon_Sword, "Item.Weapon.Sword", "武器身份：剑");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Weapon_Sheath, "Item.Weapon.Sheath", "武器身份：剑鞘");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Weapon_GuardianWeapon, "Item.Weapon.GuardianWeapon", "武器身份：守卫武器");

	/***  Player：玩家能力、冷却、事件与状态   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Ability_Weapon_Equip_Sword, "Player.Ability.Weapon.Equip.Sword", "玩家能力：装备剑");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Ability_Weapon_Unequip_Sword, "Player.Ability.Weapon.Unequip.Sword", "玩家能力：收剑");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Ability_Weapon_Light, "Player.Ability.Weapon.Light", "玩家能力：轻击");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Ability_Weapon_Heavy, "Player.Ability.Weapon.Heavy", "玩家能力：重击");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Ability_Weapon_Primary, "Player.Ability.Weapon.Primary", "玩家能力：技能一");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Ability_Weapon_Secondary, "Player.Ability.Weapon.Secondary", "玩家能力：技能二");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Ability_Dash, "Player.Ability.Dash", "玩家能力：闪避（未使用，保留备用）");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Cooldown_Light, "Player.Cooldown.Light", "玩家冷却：轻击");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Cooldown_Heavy, "Player.Cooldown.Heavy", "玩家冷却：重击");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Cooldown_Primary, "Player.Cooldown.Primary", "玩家冷却：技能一");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Cooldown_Secondary, "Player.Cooldown.Secondary", "玩家冷却：技能二");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Cooldown_Unequip, "Player.Cooldown.Unequip", "玩家冷却：收剑");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Event_Weapon_Equip_Sword, "Player.Event.Weapon.Equip.Sword", "玩家事件：装备剑");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Event_Weapon_Unequip_Sword, "Player.Event.Weapon.Unequip.Sword", "玩家事件：收剑");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Status_Dodging, "Player.Status.Dodging", "玩家状态：闪避中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Player_Status_Pickupable, "Player.Status.Pickupable", "玩家状态：可拾取");

	/***  Enemy：敌人能力与状态   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enemy_Ability_Weapon_Light, "Enemy.Ability.Weapon.Light", "敌人能力：轻击");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Enemy_Status_Strafing, "Enemy.Status.Strafing", "敌人状态：横移");

	/***  Shared：玩家与敌人公用   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Ability_Dead, "Shared.Ability.Dead", "共享能力：死亡");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Ability_HitReact, "Shared.Ability.HitReact", "共享能力：受击反应");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Event_MeleeHit, "Shared.Event.MeleeHit", "共享事件：近战命中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Event_HitReact, "Shared.Event.HitReact", "共享事件：受击反应");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Event_Dodge_MoveStart, "Shared.Event.Dodge.MoveStart", "共享事件：闪避位移开始");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Event_Dodge_MoveEnd, "Shared.Event.Dodge.MoveEnd", "共享事件：闪避位移结束");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Status_Dead, "Shared.Status.Dead", "共享状态：死亡");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Status_HitReact, "Shared.Status.HitReact", "共享状态：受击反应");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Status_InCombat, "Shared.Status.InCombat", "共享状态：战斗中");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Status_Sprinting, "Shared.Status.Sprinting", "共享状态：疾跑重");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Status_Invicible, "Shared.Status.Invincible", "共享状态：无敌帧");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_SetByCaller_DamageBonusMultiplier, "Shared.SetByCaller.DamageBonusMultiplier", "SetByCaller：伤害加成倍率");
	
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Shared_Interruptible_Combat, "Shared.Interruptible.Combat", "可被战斗打断");
	
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_State_Sprint, "GameplayCue.State.Sprint", "疾跑状态特效");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(GameplayCue_Dodge, "GameplayCue.Dodge", "闪避特效");
}
