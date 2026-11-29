#pragma once

#include "CoreMinimal.h"
#include "UI/ViewModel/CombatViewModel.h"
#include "UI/ViewModel/InteractionViewModel.h"
#include "UI/Widget/WidgetActivatableBase.h"
#include "WidgetMainHudScreen.generated.h"

class UWidgetAbilityList;
class UTextBlock;
class UCommonTextBlock;
class UKitsuneCommonListView;
class UInventoryItemInstance;
class UInteractionViewModel;
class UViewModelBase;

/**
 * 
 */
UCLASS()
class KITSUNE_API UWidgetMainHudScreen : public UWidgetActivatableBase
{
	GENERATED_BODY()
	
public:
	UInventoryItemInstance* GetSelectedItemInstance() const;

protected:
	virtual void NativeOnActivated() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION(BlueprintNativeEvent, Category = "Interact")
	void OnInteractableItemChange(UInventoryItemInstance* ItemInstance, EItemInstanceAction InstanceAction);

	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "BindASCViewModel"))
	void BP_BindASCViewModel(UASCViewModel* ASCVM);
	
	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = "BindUCombatViewModel"))
	void BP_BindUCombatViewModel(UCombatViewModel* VM);

	void BindViewModelToOwner();

	void BindInteractionViewModel(UInteractionViewModel* InteractVM);

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	TObjectPtr<UKitsuneCommonListView> CommonListView_Prompt;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWidgetAbilityList> AbilityList;

	UPROPERTY(BlueprintReadOnly, Category = "Cached")
	TObjectPtr<UInteractionViewModel> BoundInteractionViewModel;

private:
	void ChangeSelectionByOffset(int32 Offset) const;
};
