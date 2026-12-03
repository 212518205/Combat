#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "KitsuneProgressBar.generated.h"

class UCommonTextBlock;
class UProgressBar;
class UCommonNumericTextBlock;

/**
 * 
 */
UCLASS()
class KITSUNE_API UKitsuneProgressBar : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Progress")
	void SetPercentTo(float InPercent, float InDuration);
	
	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UProgressBar> ProgressBar_Base;
	
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional))
	TObjectPtr<UCommonNumericTextBlock> TextBlock_Base; 

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	float StartPercent = 0.f;

	float TargetPercent = 0.f;

	float TweenDuration = 0.f;

	float TweenElapsed = 0.f;

	bool bTweening = false;
};
