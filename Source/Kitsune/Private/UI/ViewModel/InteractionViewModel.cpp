#include "UI/ViewModel/InteractionViewModel.h"

#include "Component/Interaction/InteractionComponent.h"
#include "Inventory/InventoryItemInstance.h"

bool UInteractionViewModel::CanCreateFor(const FViewModelHostInfo& HostInfo) const
{
	return HostInfo.bLocallyControlled;
}

UObject* UInteractionViewModel::ResolveSource() const
{
	const AActor* Owner = GetOwnerActor();
	if (!IsValid(Owner)) return nullptr;

	return Owner->FindComponentByClass<UInteractionComponent>();
}

void UInteractionViewModel::OnBind(UObject* Source)
{
	UInteractionComponent* Comp = Cast<UInteractionComponent>(Source);
	if (!IsValid(Comp)) return;

	Comp->OnItemOverlapChanged.AddUObject(this, &UInteractionViewModel::HandleItemOverlapChanged);
	CachedComp = Comp;
}

void UInteractionViewModel::OnSync(UObject* Source) 
{
	UInteractionComponent* Comp = Cast<UInteractionComponent>(Source);
	if (!IsValid(Comp)) return;

	CachedComp = Comp;

	OverlappedItemInstances.Reset();
	for (const TObjectPtr<UInventoryItemInstance>& Entry : Comp->GetOverlappedItemInstances())
	{
		UInventoryItemInstance* ItemInstance = Entry.Get();
		if (!IsValid(ItemInstance)) continue;

		OverlappedItemInstances.AddUnique(ItemInstance);
	}
}

void UInteractionViewModel::OnSourceLost() 
{
	if (UInteractionComponent* Comp = CachedComp.Get(); IsValid(Comp))
	{
		Comp->OnItemOverlapChanged.RemoveAll(this);
	}

	CachedComp.Reset();
	OverlappedItemInstances.Reset();
}

void UInteractionViewModel::HandleItemOverlapChanged(UInventoryItemInstance* ItemInstance, const EItemInstanceAction InstanceAction)
{
	if (InstanceAction == EItemInstanceAction::EAddInstance)
	{
		AddInteractableItemInstance(ItemInstance);
	}
	else
	{
		RemoveInteractableItemInstance(ItemInstance);
	}
}

void UInteractionViewModel::AddInteractableItemInstance(UInventoryItemInstance* ItemInstance)
{
	if (!IsValid(ItemInstance) || OverlappedItemInstances.Contains(ItemInstance)) return;

	OverlappedItemInstances.Add(ItemInstance);
	OnInteractableItemChange.Broadcast(ItemInstance, EItemInstanceAction::EAddInstance);
}

void UInteractionViewModel::RemoveInteractableItemInstance(UInventoryItemInstance* ItemInstance)
{
	if (!IsValid(ItemInstance) || OverlappedItemInstances.Remove(ItemInstance) == 0) return;

	OnInteractableItemChange.Broadcast(ItemInstance, EItemInstanceAction::ERemoveInstance);
}
