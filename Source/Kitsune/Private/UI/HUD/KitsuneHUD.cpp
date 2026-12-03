#include "UI/HUD/KitsuneHUD.h"

#include "Blueprint/GameViewportSubsystem.h"
#include "UI/Widget/WidgetPrimaryLayout.h"
#include "UIManagerSubsystem.h"

void AKitsuneHUD::BeginPlay()
{
	UUIManagerSubsystem* UIManager = UUIManagerSubsystem::GetUIManager(this);
	UWidgetPrimaryLayout* Layout = UIManager ? UIManager->GetRegisteredPrimaryLayout() : nullptr;

	if (!IsValid(Layout) && UIManager && PrimaryLayoutClass)
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			Layout = CreateWidget<UWidgetPrimaryLayout>(GI, PrimaryLayoutClass);
			if (Layout)
			{
				UIManager->RegisterPrimaryLayoutWidget(Layout);
			}
		}
	}

	// [KS-FIX] 不能用 Layout->AddToViewport(0)：默认 slot 的 bAutoRemoveOnWorldRemoved 为 true，
	// 旧世界 CleanupWorld 时 UGameViewportSubsystem::HandleRemoveWorld 会把 GetWorld() 命中旧世界的控件
	// RemoveFromParent 掉。layout 的 Outer 是 GameInstance，此时 GetWorld() 正好是正在拆的旧世界，
	// 于是换图后 layout 和它下面所有 Slate（含各栈的 MySwitcher）全没了，push 进栈也显示不出来。
	if (IsValid(Layout) && !Layout->IsInViewport())
	{
		FGameViewportWidgetSlot Slot;         
		Slot.ZOrder = 0;
		Slot.bAutoRemoveOnWorldRemoved = false;
		if (UGameViewportSubsystem* ViewportSubsystem = UGameViewportSubsystem::Get(Layout->GetWorld()))
		{
			ViewportSubsystem->AddWidget(Layout, Slot);
		}
	}
	
	UIManager->OnWorldChangedCleanup(GetWorld());
	
	Super::BeginPlay();
}
