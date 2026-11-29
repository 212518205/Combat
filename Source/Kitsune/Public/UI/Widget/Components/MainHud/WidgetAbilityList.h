#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WidgetAbilityList.generated.h"

class UASCViewModel;
class UViewModelBase;
class UWidgetAbilityEntry;
class UHorizontalBox;

/**
 * [VMREFACTOR] TODO 下一步（未做）：把 5 个 Entry 直接在 WBP Designer 里摆好，
 * [VMREFACTOR] TODO 代码侧只用 GetChildAt(SlotIndex)，就能彻底删掉 BuildSlots 与两个 RowCount
 */
UCLASS()
class KITSUNE_API UWidgetAbilityList : public UUserWidget
{
	GENERATED_BODY()
	
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UFUNCTION()
	void HandleAbilityChanged();

	void BindViewModelToOwner();

	void BindViewModel(UASCViewModel* VM);

	void BuildSlots();

	void RefreshAbilitySlots();

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> HorizontalBox_Up;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	TObjectPtr<UHorizontalBox> HorizontalBox_Down;

	UPROPERTY(EditDefaultsOnly, Category = "Class")
	TSubclassOf<UWidgetAbilityEntry> AbilityEntryClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 UpRowSlotCount = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 DownRowSlotCount = 2;

private:
	TWeakObjectPtr<UASCViewModel> BoundViewModel;

	TArray<TObjectPtr<UWidgetAbilityEntry>> Slots;
};
