#pragma once

#include "CoreMinimal.h"
#include "GameplayTags.h"
#include "WidgetActivatableBase.h"
#include "WidgetPrimaryLayout.generated.h"

class UKitsuneActivatableWidgetStack;
struct FGameplayTag;
class UCommonActivatableWidget;
class UCommonActivatableWidgetContainerBase;

/**
 * 
 */
UCLASS(Abstract, BlueprintType, meta = (DisableNaiveTick))
class KITSUNE_API UWidgetPrimaryLayout : public UWidgetActivatableBase
{
	GENERATED_BODY()
	
protected:
	virtual void NativeOnInitialized() override;
	
public:
	UFUNCTION(BlueprintCallable)
	void RegisterWidgetStack(UPARAM(meta = (Categories = "UI.WidgetStack")) FGameplayTag InTag, UKitsuneActivatableWidgetStack*
	                         InStack);

	UFUNCTION(BlueprintCallable)
	UKitsuneActivatableWidgetStack* FindWidgetStackByTag(UPARAM(meta = (Categories = "UI.WidgetStack")) FGameplayTag InTag)const;
	
	UFUNCTION(BlueprintCallable)
	void ClearWidgetStackByTag(UPARAM(meta = (Categories = "UI.WidgetStack")) FGameplayTag InTag) const;
	
	UFUNCTION(BlueprintCallable)
	void PopWidgetStackByTag(UPARAM(meta = (Categories = "UI.WidgetStack")) FGameplayTag InTag) const;
	
	UCommonActivatableWidget* GetTopWidget(const FGameplayTag& WidgetStackTag) const;
	void UpdateInteractState() const;	
	
private:
	UPROPERTY(Transient)
	TMap<FGameplayTag, UKitsuneActivatableWidgetStack*> GameplayTagToStackMap;
};
