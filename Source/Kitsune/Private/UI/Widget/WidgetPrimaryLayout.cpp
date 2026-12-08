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

UCommonActivatableWidget* UWidgetPrimaryLayout::GetTopWidget(const FGameplayTag& WidgetStackTag) const
{
	// 用 FindRef 而不是 FindWidgetStackByTag：Frontend 只注册了部分栈，查不到时返回空即可
	UKitsuneActivatableWidgetStack* const* Found = GameplayTagToStackMap.Find(WidgetStackTag);
	return (Found && *Found) ? (*Found)->GetActiveWidget() : nullptr;
}

void UWidgetPrimaryLayout::UpdateInteractState() const
{
	if (!GetOwningPlayerPawn()) return;

	if (const UCommonActivatableWidget* TopWidget = GetTopWidget(KitsuneGameplayTags::UI_WidgetStack_HudStack); TopWidget && TopWidget->IsA(UWidgetMainHudScreen::StaticClass()))
	{
		UKitsuneFunctionLibrary::AddGameplayTagToActorIfNone(GetOwningPlayerPawn(), KitsuneGameplayTags::Player_Status_Pickupable);
	}else
	{
		UKitsuneFunctionLibrary::TryRemoveGameplayTagFromActor(GetOwningPlayerPawn(), KitsuneGameplayTags::Player_Status_Pickupable);
	}
	
}
