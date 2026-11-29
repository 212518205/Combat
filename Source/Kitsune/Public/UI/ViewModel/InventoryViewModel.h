#pragma once

#include "CoreMinimal.h"
#include "CommonTypes/EnumTypes.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "InventoryViewModel.generated.h"

class UInventoryComponent;
class UInventoryItemInstance;
class UInventorySlotData;

USTRUCT()
struct FInventoryCategoryItems
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInventoryItemInstance>> Items;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCategoryCapacityChangedDelegate, FName, CategoryID, int32, CategoryCapacity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInventoryItemChangedDelegate, UInventoryItemInstance*, ItemInstance, EInventoryItemChangeType, ChangeType);

/**
 * 
 */
UCLASS()
class KITSUNE_API UInventoryViewModel : public UViewModelBase
{
	GENERATED_BODY()

public:
	virtual bool CanCreateFor(const FViewModelHostInfo& HostInfo) const override;

	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnCategoryCapacityChangedDelegate CategoryCapacityChanged;

	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnInventoryItemChangedDelegate OnInventoryItemChanged;

	/***  库存查询   `BC@` ***/
	static TArray<TPair<FName, FText>> GetAllInventoryCategories();
	TArray<UInventorySlotData*> GetDisplaySlotsByCategory(FName CategoryID) const;
	
protected:
	virtual UObject* ResolveSource() const override;

	virtual void OnBind(UObject* Source) override;
	virtual void OnSync(UObject* Source) override;
	virtual void OnSourceLost() override; 
private:
	UFUNCTION()
	void HandleCategoryCapacityChanged(FName CategoryID, int32 CategoryCapacity);

	UFUNCTION()
	void HandleInventoryItemChanged(UInventoryItemInstance* ItemInstance, EInventoryItemChangeType ChangeType);

	UPROPERTY(Transient)
	TMap<FName, int32> CapacityByCategory;

	UPROPERTY(Transient)
	TMap<FName, FInventoryCategoryItems> ItemsByCategory;

	TWeakObjectPtr<UInventoryComponent> CachedISC;
};
