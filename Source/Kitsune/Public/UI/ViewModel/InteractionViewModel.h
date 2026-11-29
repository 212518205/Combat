#pragma once

#include "CoreMinimal.h"
#include "CommonTypes/EnumTypes.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "InteractionViewModel.generated.h"

class UInventoryItemInstance;
class UInteractionComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInteractableItemChangeDelegate, UInventoryItemInstance*, ItemInstance, EItemInstanceAction, InstanceAction);

/**
 * 
 */
UCLASS()
class KITSUNE_API UInteractionViewModel : public UViewModelBase
{
	GENERATED_BODY()

public:
	virtual bool CanCreateFor(const FViewModelHostInfo& HostInfo) const override;

	void AddInteractableItemInstance(UInventoryItemInstance* ItemInstance);
	void RemoveInteractableItemInstance(UInventoryItemInstance* ItemInstance);

	const TArray<UInventoryItemInstance*>& GetOverlappedItemInstances() const { return OverlappedItemInstances; }

	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnInteractableItemChangeDelegate OnInteractableItemChange;

protected:
	virtual UObject* ResolveSource() const override;
	virtual void OnBind(UObject* Source) override;
	virtual void OnSync(UObject* Source) override;
	virtual void OnSourceLost() override; 

	void HandleItemOverlapChanged(UInventoryItemInstance* ItemInstance, EItemInstanceAction InstanceAction);

	UPROPERTY(BlueprintReadWrite, Category = "ViewModel | Interact")
	TArray<UInventoryItemInstance*> OverlappedItemInstances;

	TWeakObjectPtr<UInteractionComponent> CachedComp;
};
