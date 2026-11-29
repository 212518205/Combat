// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widget/WidgetPrimaryLayout.h"

#include "CommonActivatableWidget.h"
#include "FunctionLibrary/KitsuneFunctionLibrary.h"
#include "GameplayTag/KitsuneGameplayTag.h"
#include "UI/KitsuneActivatableWidgetStack.h"
#include "UI/Widget/Game/WidgetMainHudScreen.h"
#include "Widgets/CommonActivatableWidgetContainer.h"


void UWidgetPrimaryLayout::NativeOnInitialized()
{
	Super::NativeOnInitialized();
}

void UWidgetPrimaryLayout::RegisterWidgetStack(UPARAM(meta = (Categories = "UI.WidgetStack")) FGameplayTag InTag,
                                               UKitsuneActivatableWidgetStack* InStack)
{
	if (IsDesignTime())return;
	
	if (!GameplayTagToStackMap.Contains(InTag))
	{
		GameplayTagToStackMap.Add(InTag, InStack);
	}
	
}

UKitsuneActivatableWidgetStack* UWidgetPrimaryLayout::FindWidgetStackByTag(UPARAM(meta = (Categories = "UI.WidgetStack")) FGameplayTag InTag)const
{
	checkf(GameplayTagToStackMap.Contains(InTag), TEXT("GameplayTagToStackMap no find stack by %s"), *InTag.ToString());
	return GameplayTagToStackMap.FindRef(InTag);
}

void UWidgetPrimaryLayout::ClearWidgetStackByTag(UPARAM(meta = (Categories = "UI.WidgetStack")) FGameplayTag InTag) const
{
	UKitsuneActivatableWidgetStack* WidgetStack = FindWidgetStackByTag(InTag);
	if (!WidgetStack)return;
	
	WidgetStack->ClearStack();
}

void UWidgetPrimaryLayout::PopWidgetStackByTag(FGameplayTag InTag) const
{
	UKitsuneActivatableWidgetStack* WidgetStack = FindWidgetStackByTag(InTag);;
	if (!WidgetStack)return;
	
	WidgetStack->PopWidget();
}

UCommonActivatableWidget* UWidgetPrimaryLayout::GetTopWidget() const
{
	FGameplayTag StackTags[3] = {
		KitsuneGameplayTags::UI_WidgetStack_HudStack,
		KitsuneGameplayTags::UI_WidgetStack_GameMenu,
		KitsuneGameplayTags::UI_WidgetStack_ModalStack
	};
	UCommonActivatableWidget* TopWidget = nullptr;
	
	for (const FGameplayTag& StackTag : StackTags)
	{
		// [KS-CRASH-FIX] FrontEnd 只注册了 FrontendStack / ModalStack，HudStack 和 GameMenu 不存在。
		// 原写法 FindRef(StackTag)->GetActiveWidget() 会直接对 nullptr 解引用。
		const UKitsuneActivatableWidgetStack* Stack = GameplayTagToStackMap.FindRef(StackTag);
		if (!Stack) continue;

		if (UCommonActivatableWidget* DisplayWidget = Stack->GetActiveWidget(); DisplayWidget && DisplayWidget->IsActivated())
		{
			TopWidget = DisplayWidget;
		}
	}
	
	return TopWidget;
}

void UWidgetPrimaryLayout::UpdateInteractState() const
{
	// [KS-CRASH-FIX] 没有 Pawn（FrontEnd、未 Possess、观战）时，"能否拾取"这件事没有意义，
	// 直接跳过，避免下游去取 ASC 时拿到 nullptr
	if (!GetOwningPlayerPawn()) return;

	if (const UCommonActivatableWidget* TopWidget = GetTopWidget(); TopWidget && TopWidget->IsA(UWidgetMainHudScreen::StaticClass()))
	{
		UKitsuneFunctionLibrary::AddGameplayTagToActorIfNone(GetOwningPlayerPawn(), KitsuneGameplayTags::Player_Status_Pickupable);
	}else
	{
		UKitsuneFunctionLibrary::TryRemoveGameplayTagFromActor(GetOwningPlayerPawn(), KitsuneGameplayTags::Player_Status_Pickupable);
	}
	
}
