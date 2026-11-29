#include "UI/Widget/Game/WidgetBackpackScreen.h"

#include "Inventory/InventoryComponent.h"
#include "UI/DataObjects/Inventory/InventorySlotData.h"  
#include "UI/ViewModel/InventoryViewModel.h"
#include "UI/ViewModel/ViewModelWorldSubsystem.h"
#include "UI/Widget/Components/KitsuneCommonTileView.h"
#include "UI/Widget/Components/KitsuneTabListWidgetBase.h"

void UWidgetBackpackScreen::NativeOnActivated()
{
	Super::NativeOnActivated();
	if (UViewModelWorldSubsystem* VMReg = UViewModelWorldSubsystem::Get(this))
	{
		VMReg->Get<UInventoryViewModel>(GetOwningPlayerPawn(), this,
			[this](UInventoryViewModel* ReadyVM)
			{
				BindInventoryViewModel(ReadyVM);
			});
	}

	for (const auto& [CategoryID, DisplayName] : UInventoryViewModel::GetAllInventoryCategories())
	{
		if (TabList_BagCategory->GetTabButtonBaseByID(CategoryID))continue;
		TabList_BagCategory->RequestRegisterTab(CategoryID, DisplayName);
	}
}

void UWidgetBackpackScreen::NativeOnDeactivated()
{
	if (UInventoryViewModel* VM = BoundInventoryViewModel.Get())
	{
		VM->CategoryCapacityChanged.RemoveDynamic(this, &ThisClass::HandleCapacityChanged);
		VM->OnInventoryItemChanged.RemoveDynamic(this, &ThisClass::HandleInventoryItemChanged);
	}
	BoundInventoryViewModel = nullptr;

	Super::NativeOnDeactivated();
}

void UWidgetBackpackScreen::BindInventoryViewModel(UInventoryViewModel* VM)
{
	if (BoundInventoryViewModel.Get() == VM) return;

	if (UInventoryViewModel* OldVM = BoundInventoryViewModel.Get())
	{
		OldVM->CategoryCapacityChanged.RemoveDynamic(this, &ThisClass::HandleCapacityChanged);
		OldVM->OnInventoryItemChanged.RemoveDynamic(this, &ThisClass::HandleInventoryItemChanged);
	}
	BoundInventoryViewModel = nullptr;

	if (!IsValid(VM) || !VM->IsReady()) return;

	VM->CategoryCapacityChanged.AddUniqueDynamic(this, &ThisClass::HandleCapacityChanged);
	VM->OnInventoryItemChanged.AddUniqueDynamic(this, &ThisClass::HandleInventoryItemChanged);
	BoundInventoryViewModel = VM;

	RefreshCurrentTab();
}

void UWidgetBackpackScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	
	TabList_BagCategory->OnTabSelected.AddUniqueDynamic(this, &ThisClass::OnTabSelected);
}

void UWidgetBackpackScreen::OnTabSelected(const FName TabID)
{
	CurrentTabID = TabID;
	RefreshCurrentTab();
}

void UWidgetBackpackScreen::RefreshCurrentTab()
{
	if (CurrentTabID == NAME_None)return;

	if (const UInventoryViewModel* VM = BoundInventoryViewModel.Get())
	{
		const TArray<UInventorySlotData*>& RawSlots = VM->GetDisplaySlotsByCategory(CurrentTabID);
		TileView_Backpack->SetListItems(RawSlots);
	}
	TileView_Backpack->RequestRefresh();
}

void UWidgetBackpackScreen::HandleCapacityChanged(FName CategoryID, int32 CategoryCapacity)
{
	if (CategoryID == CurrentTabID)
	{
		RefreshCurrentTab();
	}
}

void UWidgetBackpackScreen::HandleInventoryItemChanged(UInventoryItemInstance* Instance, EInventoryItemChangeType ChangeType)
{
	RefreshCurrentTab();
}
