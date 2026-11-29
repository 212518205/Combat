#include "UI/Widget/Game/WidgetMainHudScreen.h"

#include "Inventory/InventoryItemInstance.h"
#include "UI/ViewModel/CombatViewModel.h"
#include "UI/ViewModel/InteractionViewModel.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "UI/ViewModel/ASCViewModel.h"
#include "UI/ViewModel/ViewModelWorldSubsystem.h"
#include "UI/Widget/Components/KitsuneCommonListView.h"
#include "UI/Widget/Components/MainHud/WidgetAbilityList.h"

void UWidgetMainHudScreen::BindViewModelToOwner()
{
	APawn* Pawn = GetOwningPlayerPawn();
	if (!IsValid(Pawn)) return;

	if (UViewModelWorldSubsystem* VMReg = UViewModelWorldSubsystem::Get(this))
	{
		VMReg->Get<UInteractionViewModel>(Pawn, this,
			[this](UInteractionViewModel* VM)
			{
				BindInteractionViewModel(VM);
			});
		VMReg->Get<UASCViewModel>(Pawn, this, 
			[this](UASCViewModel* VM)
			{
				BP_BindASCViewModel(VM);
			});
		VMReg->Get<UCombatViewModel>(Pawn, this, 
			[this](UCombatViewModel* VM)
			{
				BP_BindUCombatViewModel(VM);
			});
	}
}

void UWidgetMainHudScreen::BindInteractionViewModel(UInteractionViewModel* InteractVM)
{
	if (BoundInteractionViewModel.Get() == InteractVM) return;

	if (UInteractionViewModel* OldVM = BoundInteractionViewModel.Get())
	{
		OldVM->OnInteractableItemChange.RemoveDynamic(this, &ThisClass::OnInteractableItemChange);
	}
	BoundInteractionViewModel = nullptr;

	if (!IsValid(InteractVM) || !InteractVM->IsReady()) return;

	InteractVM->OnInteractableItemChange.AddUniqueDynamic(this, &ThisClass::OnInteractableItemChange);
	BoundInteractionViewModel = InteractVM;
}

void UWidgetMainHudScreen::OnInteractableItemChange_Implementation(UInventoryItemInstance* ItemInstance,
                                                                   EItemInstanceAction InstanceAction)
{
	if (!ItemInstance)return;

	check(CommonListView_Prompt);

	const UInteractionViewModel* InteractVM = BoundInteractionViewModel.Get();
	const bool bOverlapped = InteractVM && InteractVM->GetOverlappedItemInstances().Contains(ItemInstance);

	switch (InstanceAction)
	{
	case EItemInstanceAction::EAddInstance:
		if (bOverlapped)
		{
			CommonListView_Prompt->AddItem(ItemInstance);
		}
		break;

	case EItemInstanceAction::ERemoveInstance:
		if (!bOverlapped)
		{
			CommonListView_Prompt->RemoveItem(ItemInstance);
		}
		break;

	default:
		break;
	}

	CommonListView_Prompt->RequestRefresh();
}

UInventoryItemInstance* UWidgetMainHudScreen::GetSelectedItemInstance() const
{
	if (!CommonListView_Prompt) return nullptr;

	UInventoryItemInstance* ItemInstance = CommonListView_Prompt->GetSelectedItem<UInventoryItemInstance>();
	if (CommonListView_Prompt->GetListItems().Num() == 0)return nullptr;
	if (!ItemInstance)
	{
		ItemInstance = Cast<UInventoryItemInstance>(CommonListView_Prompt->GetItemAt(0));
	}
	
	return ItemInstance;
}

void UWidgetMainHudScreen::NativeOnActivated()
{
	Super::NativeOnActivated();

	BindViewModelToOwner();
}

void UWidgetMainHudScreen::NativeDestruct()
{
	if (UInteractionViewModel* InteractVM = BoundInteractionViewModel.Get())
	{
		InteractVM->OnInteractableItemChange.RemoveAll(this);
	}
	BoundInteractionViewModel = nullptr;

	Super::NativeDestruct();
}

FReply UWidgetMainHudScreen::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!CommonListView_Prompt)return FReply::Unhandled();
	if (const float WheelDelta = InMouseEvent.GetWheelDelta(); WheelDelta != 0.f)
	{
		const int32 Offset = WheelDelta > 0.f ? -1 : 1;
		ChangeSelectionByOffset(Offset);
		return FReply::Handled();
	}
	
	return Super::NativeOnMouseWheel(InGeometry, InMouseEvent);
}

void UWidgetMainHudScreen::ChangeSelectionByOffset(const int32 Offset) const
{
	if (!CommonListView_Prompt)return;

	const int EntryNum = CommonListView_Prompt->GetNumItems();
	if (EntryNum == 0)return;

	const UObject* CurItem = CommonListView_Prompt->GetSelectedItem();
	int CurIndex = CommonListView_Prompt->GetIndexForItem(CurItem);
	CurIndex = FMath::Max(CurIndex, 0);

	int NewIndex = (CurIndex + Offset) % EntryNum;
	if (NewIndex < 0)NewIndex += EntryNum;
	CommonListView_Prompt->SetSelectedIndex(NewIndex);
}
