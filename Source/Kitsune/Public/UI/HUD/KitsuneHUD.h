#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/HUD.h"
#include "KitsuneHUD.generated.h"


class UWidgetPrimaryLayout;

USTRUCT(BlueprintType)
struct FKitsuneInitialWidgetConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Categories = "UI.WidgetStack"))
	FGameplayTag StackTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Categories = "UI.Widget"))
	FGameplayTag WidgetTag;

	bool IsValid() const { return StackTag.IsValid() && WidgetTag.IsValid(); }
};


/**
 * 
 */
UCLASS()
class KITSUNE_API AKitsuneHUD : public AHUD
{
	GENERATED_BODY()

public:
protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FKitsuneInitialWidgetConfig WidgetConfig;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UWidgetPrimaryLayout> PrimaryLayoutClass;
};
