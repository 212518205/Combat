#include "UI/Widget/Components/MainHud/WidgetAbilityList.h"

#include "Components/HorizontalBox.h"
#include "UI/ViewModel/ASCViewModel.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "UI/ViewModel/ViewModelWorldSubsystem.h"
#include "UI/Widget/Components/MainHud/WidgetAbilityEntry.h"

void UWidgetAbilityList::NativeConstruct()
{
	Super::NativeConstruct();

	BuildSlots();

	BindViewModelToOwner();
}

void UWidgetAbilityList::BuildSlots()
{
	const auto EnsureRow = [this](UHorizontalBox* Row, const int32 DesiredCount)
	{
		while (Row->GetChildrenCount() > DesiredCount)
		{
			Row->RemoveChildAt(Row->GetChildrenCount() - 1);
		}

		while (Row->GetChildrenCount() < DesiredCount)
		{
			UWidgetAbilityEntry* Entry = CreateWidget<UWidgetAbilityEntry>(this, AbilityEntryClass);
			if (!Entry) break;

			Entry->SetVisibility(ESlateVisibility::Collapsed);
			Row->AddChild(Entry);
		}
	};

	EnsureRow(HorizontalBox_Up, UpRowSlotCount);
	EnsureRow(HorizontalBox_Down, DownRowSlotCount);

	Slots.Reset();
	const auto AppendRow = [this](const UHorizontalBox* Row)
	{
		if (!Row) return;

		for (int32 Index = 0; Index < Row->GetChildrenCount(); ++Index)
		{
			if (UWidgetAbilityEntry* Entry = Cast<UWidgetAbilityEntry>(Row->GetChildAt(Index)))
			{
				Slots.Add(Entry);
			}
		}
	};

	AppendRow(HorizontalBox_Up);
	AppendRow(HorizontalBox_Down);
}

void UWidgetAbilityList::BindViewModelToOwner()
{
	if (UViewModelWorldSubsystem* VMReg = UViewModelWorldSubsystem::Get(this))
	{
		VMReg->Get<UASCViewModel>(GetOwningPlayerPawn(), this,
			[this](UASCViewModel* ReadyVM)
			{
				BindViewModel(ReadyVM);
			});
	}
}

void UWidgetAbilityList::BindViewModel(UASCViewModel* VM)
{
	if (BoundViewModel.Get() == VM) return;

	if (UASCViewModel* OldVM = BoundViewModel.Get())
	{
		OldVM->OnAbilityChanged.RemoveDynamic(this, &ThisClass::HandleAbilityChanged);
	}
	BoundViewModel = nullptr;

	if (!IsValid(VM) || !VM->IsReady()) return;

	VM->OnAbilityChanged.AddUniqueDynamic(this, &ThisClass::HandleAbilityChanged);
	BoundViewModel = VM;

	RefreshAbilitySlots();
}

void UWidgetAbilityList::NativeDestruct()
{
	if (UASCViewModel* VM = BoundViewModel.Get())
	{
		VM->OnAbilityChanged.RemoveDynamic(this, &ThisClass::HandleAbilityChanged);
	}
	BoundViewModel = nullptr;

	Super::NativeDestruct();
}

void UWidgetAbilityList::HandleAbilityChanged()
{
	RefreshAbilitySlots();
}

void UWidgetAbilityList::RefreshAbilitySlots()
{
	UASCViewModel* VM = BoundViewModel.Get();
	if (!VM) return;

	for (int32 SlotIndex = 0; SlotIndex < Slots.Num(); ++SlotIndex)
	{
		UWidgetAbilityEntry* Entry = Slots[SlotIndex];
		if (!IsValid(Entry)) continue;

		if (FAbilityUIData Data; VM->FindAbilityBySlot(SlotIndex, Data))
		{
			Entry->AbilityEntryInitialize(Data);
			Entry->ApplyCooldownContext(VM, Data.CooldownTag);
		}
		else
		{
			Entry->ClearAbilityEntry();
			Entry->ForceCollapse();
		}
	}
}
