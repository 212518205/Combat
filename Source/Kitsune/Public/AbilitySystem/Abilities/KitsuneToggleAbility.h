// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "KitsuneGameplayAbility.h"
#include "KitsuneToggleAbility.generated.h"

/**
 * 开关型能力父类：第一次按下开启（结算一次花费），再按一次关闭。
 */
UCLASS(Abstract, Blueprintable)
class KITSUNE_API UKitsuneToggleAbility : public UKitsuneGameplayAbility
{
	GENERATED_BODY()

public:
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;
	virtual void OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	UFUNCTION(BlueprintPure)
	bool IsToggleOn() const;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;

	void HandleToggleTagChanged(const FGameplayTag NewTag, int32 TagCount);
	virtual void HandleToggleStateChanged(const bool bNewState);
	
	UFUNCTION(BlueprintImplementableEvent)
	void OnToggleStateChanged(const bool bNewState);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (Categories = "Shared.Status"))
	FGameplayTag ToggleStateTag;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Toggle")
	TSubclassOf<UGameplayEffect> ToggleOnEffect;

private:
	FDelegateHandle ToggleTagEventHandle;
};
