#include "Component/Interaction/InteractionComponent.h"

#include "GameFramework/Pawn.h"
#include "Inventory/InventoryComponent.h"
#include "Inventory/InventoryItemInstance.h"

void UInteractionComponent::AddInteractableItem_Implementation(UInventoryItemInstance* ItemInstance)
{
	if (ItemInstance && ItemInstance->HasFeature(EInventoryItemFeature::Interactable))
	{
		ItemOverlapChange(ItemInstance, EItemInstanceAction::EAddInstance);
	}
}

void UInteractionComponent::RemoveInteractableItem_Implementation(UInventoryItemInstance* ItemInstance)
{
	if (ItemInstance && ItemInstance->HasFeature(EInventoryItemFeature::Interactable))
	{
		ItemOverlapChange(ItemInstance, EItemInstanceAction::ERemoveInstance);
	}
}

UInteractionComponent::UInteractionComponent()
{
	SetIsReplicatedByDefault(true);
}

void UInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	OnItemOverlapChanged.Clear();
	OverlappedItemInstances.Reset();

	Super::EndPlay(EndPlayReason);
}

void UInteractionComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

}

void UInteractionComponent::ItemOverlapChange_Implementation(UInventoryItemInstance* ItemInstance, const EItemInstanceAction InstanceAction)
{
	if (!IsValid(ItemInstance)) return;

	if (InstanceAction == EItemInstanceAction::EAddInstance)
	{
		if (OverlappedItemInstances.Contains(ItemInstance)) return;

		OverlappedItemInstances.Add(ItemInstance);
	}
	else
	{
		if (OverlappedItemInstances.Remove(ItemInstance) == 0) return;
	}

	OnItemOverlapChanged.Broadcast(ItemInstance, InstanceAction);
}
