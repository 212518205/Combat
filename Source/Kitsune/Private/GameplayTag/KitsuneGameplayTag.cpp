// Fill out your copyright notice in the Description page of Project Settings.


#include "GameplayTag/KitsuneGameplayTag.h"


namespace KitsuneGameplayTags
{

	UE_DEFINE_GAMEPLAY_TAG(Message_LiangYiPaste, "Message.LiangYiPaste");
	//Frontend widget stack
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_ModalStack, "UI.WidgetStack.ModalStack");
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_GameMenu, "UI.WidgetStack.GameMenu");
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_HudStack, "UI.WidgetStack.HudStack");
	UE_DEFINE_GAMEPLAY_TAG(UI_WidgetStack_FrontendStack, "UI.WidgetStack.FrontendStack");

	//Frontend widgets
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_PressAnyKeyScreen, "UI.Widget.PressAnyKeyScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_LoginScreen, "UI.Widget.LoginScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_MainMenuScreen, "UI.Widget.MainMenuScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_OptionsScreen, "UI.Widget.OptionsScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_ConfirmScreen, "UI.Widget.ConfirmScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_MainHudScreen, "UI.Widget.MainHudScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_LocalMenuScreen, "UI.Widget.LocalMenuScreen");
	UE_DEFINE_GAMEPLAY_TAG(UI_Widget_BackpackScreen, "UI.Widget.BackpackScreen");

	/*** `@BC`   描述: UI ListView ListEntryData用途   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(UI_ListEntryPurpose_Interact, "UI.ListEntryPurpose.Interact");
	UE_DEFINE_GAMEPLAY_TAG(UI_ListEntryPurpose_Back, "UI.ListEntryPurpose.Back");
	UE_DEFINE_GAMEPLAY_TAG(UI_ListEntryPurpose_Chat, "UI.ListEntryPurpose.Chat");
	
	/***  UI需要显示的一些信息，存储在DeveloperSetting中，一些由于低等级没有但实际需要显示完整的内容   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(UI_CategoryDisplay_Inventory_Item, "UI_CategoryDisplay.Inventory.Item");
	UE_DEFINE_GAMEPLAY_TAG(UI_CategoryDisplay_Menu, "UI_CategoryDisplay.Menu");

	/** Input Tag*/
	UE_DEFINE_GAMEPLAY_TAG(InputTag_LeftMouse, "InputTag.LeftMouse");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_WeaponAbility_LeftMouse, "InputTag.WeaponAbility.LeftMouse");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_WeaponAbility_RightMouse, "InputTag.WeaponAbility.RightMouse");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_WeaponAbility_ZKey, "InputTag.WeaponAbility.ZKey");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_WeaponAbility_QKey, "InputTag.WeaponAbility.QKey");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_WeaponAbility_EKey, "InputTag.WeaponAbility.EKey");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_WeaponAbility_DrawSword, "InputTag.WeaponAbility.DrawSword");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_WeaponAbility_TabKey, "InputTag.WeaponAbility.Tab");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_TabKey, "InputTag.Tab");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Space, "InputTag.Space");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Shift, "InputTag.Shift");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_FKey, "InputTag.FKey");
	
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Move, "InputTag.Move");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Look, "InputTag.Look");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_Jump, "InputTag.Jump");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_ToggleMouseMode, "InputTag.ToggleMouseMode");
	UE_DEFINE_GAMEPLAY_TAG(InputTag_LockOrSwitchTarget, "InputTag.LockOrSwitchTarget");

	/*** `@BC`   描述: 角色能力标签   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Weapon_Equip_Sword, "Player.Ability.Weapon.Equip.Sword");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Weapon_Unequip_Sword, "Player.Ability.Weapon.Unequip.Sword");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Weapon_Light, "Player.Ability.Weapon.Light");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Weapon_Heavy, "Player.Ability.Weapon.Heavy");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Weapon_Primary, "Player.Ability.Weapon.Primary");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Weapon_Secondary, "Player.Ability.Weapon.Secondary");
	UE_DEFINE_GAMEPLAY_TAG(Player_Ability_Dash, "Player.Ability.Dash");

	/***  冷却标签   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(Player_AbilityCooldown_Light, "Player.AbilityCooldown.Light");
	UE_DEFINE_GAMEPLAY_TAG(Player_AbilityCooldown_Heavy, "Player.AbilityCooldown.Heavy");
	UE_DEFINE_GAMEPLAY_TAG(Player_AbilityCooldown_Primary, "Player.AbilityCooldown.Primary");
	UE_DEFINE_GAMEPLAY_TAG(Player_AbilityCooldown_Secondary, "Player.AbilityCooldown.Secondary");
	UE_DEFINE_GAMEPLAY_TAG(Player_AbilityCooldown_Unequip, "Player.AbilityCooldown.Unequip");
	
	/*** `@BC`   描述: 角色事件标签   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Weapon_Equip_Sword, "Player.Event.Weapon.Equip.Sword");
	UE_DEFINE_GAMEPLAY_TAG(Player_Event_Weapon_Unequip_Sword, "Player.Event.Weapon.Unequip.Sword");

	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Dodging, "Player.Status.Dodging");
	UE_DEFINE_GAMEPLAY_TAG(Player_Status_Pickupable, "Player.Status.Pickupable");

	/*** `@BC`   描述: 敌人状态标签   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Status_Strafing, "Enemy.Status.Strafing");
	UE_DEFINE_GAMEPLAY_TAG(Enemy_Ability_Light, "Enemy.Ability.Light");

	/*** `@BC`   描述: Shared 玩家敌人公用   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_MeleeHit, "Shared.Event.MeleeHit");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Event_HitReact, "Shared.Event.HitReact");
	UE_DEFINE_GAMEPLAY_TAG(Shared_SetByCaller_DamageBonusMultiplier, "Shared.SetByCaller.DamageBonusMultiplier");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_Dead, "Shared.Status.Dead");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_HitReact, "Shared.Status.HitReact");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Status_UnderAttack, "Shared.Status.UnderAttack");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Ability_Dead, "Shared.Ability.Dead");
	UE_DEFINE_GAMEPLAY_TAG(Shared_Ability_HitReact, "Shared.Ability.HitReact");

	/***  技能类型   `BC@` ***/
	UE_DEFINE_GAMEPLAY_TAG(Ability_Type_Skill, "Ability.Type.Skill");
	UE_DEFINE_GAMEPLAY_TAG(Ability_Type_Hidden, "Ability.Type.Hidden");

}
