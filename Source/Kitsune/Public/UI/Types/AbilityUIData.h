#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "AbilityUIData.generated.h"

class UTexture2D;

/**
 *
 */
USTRUCT(BlueprintType)
struct FAbilityUIData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	FString DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	TObjectPtr<UTexture2D> Icon = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	TObjectPtr<UTexture2D> AbilityTriggerKeyIcon = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	FGameplayTag CooldownTag;

	UPROPERTY(BlueprintReadOnly, Category = "Ability")
	int32 SlotIndex = INDEX_NONE;

	bool IsValid() const { return SlotIndex != INDEX_NONE; }
};
