#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "UI/Types/AbilityUIData.h"
#include "WidgetAbilityEntry.generated.h"

class UTextBlock;
class UImage;
class UProgressBar;
class UASCViewModel;
/**
 * 
 */
UCLASS()
class KITSUNE_API UWidgetAbilityEntry : public UUserWidget
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintNativeEvent)
	void AbilityEntryInitialize(const FAbilityUIData& Data);

	UFUNCTION(BlueprintNativeEvent)
	void ClearAbilityEntry();

	void ApplyCooldownContext(UASCViewModel* InViewModel, const FGameplayTag& InCooldownTag);

	void ClearCooldownContext();

	void ForceCollapse();

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	void RefreshCooldownVisual(bool bShow, float Percent, float RemainingTime);

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	TObjectPtr<UImage> Image_Ability;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidget))
	TObjectPtr<UImage> Image_TriggerKey;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> Progress_AbilityCooldown;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Text_AbilityCooldown;

private:
	TWeakObjectPtr<UASCViewModel> CooldownViewModel;

	FGameplayTag CachedCooldownTag;

	bool bWasCoolingDown = false;

};
