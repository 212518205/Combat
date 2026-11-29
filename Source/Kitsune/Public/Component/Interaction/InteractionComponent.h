
#pragma once

#include "CoreMinimal.h"
#include "CommonTypes/EnumTypes.h"
#include "Component/KitsuneExtensionComponent.h"
#include "InteractionComponent.generated.h"

class UInventoryItemInstance;

/**
 *
 */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnItemOverlapChangedDelegate, UInventoryItemInstance* /*ItemInstance*/, EItemInstanceAction /*Action*/);

/**
 * 
 */
UCLASS()
class KITSUNE_API UInteractionComponent : public UKitsuneExtensionComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(Server, Reliable)
	void AddInteractableItem(UInventoryItemInstance* ItemInstance);

	UFUNCTION(Server, Reliable)
	void RemoveInteractableItem(UInventoryItemInstance* ItemInstance);
	
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	FOnItemOverlapChangedDelegate OnItemOverlapChanged;

	const TArray<TObjectPtr<UInventoryItemInstance>>& GetOverlappedItemInstances() const { return OverlappedItemInstances; }

protected:

	UFUNCTION(Client, Reliable)
	void ItemOverlapChange(UInventoryItemInstance* ItemInstance, EItemInstanceAction InstanceAction);

	UPROPERTY()
	TArray<TObjectPtr<UInventoryItemInstance>> OverlappedItemInstances;
};
