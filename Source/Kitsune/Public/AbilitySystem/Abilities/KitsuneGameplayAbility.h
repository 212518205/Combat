#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "CommonTypes/EnumTypes.h"
#include "GameplayTag/KitsuneGameplayTag.h"
#include "KitsuneGameplayAbility.generated.h"

class UKitsuneCombatComponent;

UENUM()
enum class EKitsuneAbilityActivationPolicy :uint8
{
	OnTriggered,
	OnGiven,
};

/**
 * 
 */
UCLASS()
class KITSUNE_API UKitsuneGameplayAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	/*** `@BC`   描述: 蓝图纯函数   `BC@` ***/
	UFUNCTION(BlueprintPure, Category = "Kitsune | Ability")
	virtual UKitsuneCombatComponent* GetPawnCombatComponentFromActorInfo() const;
	
	virtual void OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec) override;

	UPROPERTY(EditDefaultsOnly, Category = "Kitsune | Info", meta = (Categories = "Ability.Type"))
	FGameplayTag AbilityTypeTag = KitsuneGameplayTags::Ability_Type_Hidden;

	/*** `@BC`   描述: 技能栏显示数据，供 ViewModel 组装 FAbilityUIData   `BC@` ***/
	UTexture2D* GetAbilityTriggerKeyIcon() const { return AbilityTriggerKeyIcon; }
	FString GetDisplayName() const { return DisplayName; }
	UTexture2D* GetAbilityIcon() const { return AbilityIcon; }
	FGameplayTag GetCooldownTag() const { return CooldownTag; }
	int32 GetSlotIndex() const { return SlotIndex; }

protected:
	/***  Owner Character   `BC@` ***/
	UFUNCTION(BlueprintCallable, meta = (ExpandBoolAsExecs = "OutBool", DeterminesOutputType = "OwnerClass", DisplayName = "GetAvatarActor"))
	AActor* K2_GetAvatarActor(TSubclassOf<AActor> OwnerClass, bool& OutBool) const;
	
	/*** `@BC`   描述: 追加能力Give是否激活策略   `BC@` ***/	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                             const FGameplayAbilityActivationInfo ActivationInfo,
	                             const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	                        const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility,
	                        bool bWasCancelled) override;

	/***  GE的创建与应用   `BC@` ***/
	UFUNCTION(BlueprintPure, Category = "Kitsune | Player")
	FGameplayEffectSpecHandle MakeDamageEffectSpecHandle(const TSubclassOf<UGameplayEffect> EffectClass,
		FGameplayTag AttackType,
		float AttackPowerMultiplier) const;

	static FActiveGameplayEffectHandle NativeApplyGameplayEffectSpecToTarget(const FGameplayEffectSpecHandle& SpecHandle,AActor* TargetActor);

	UFUNCTION(BlueprintCallable, Category = "Kitsune | Ability",
		meta = (DisplayName = "ApplyGameplayEffectSpecToTarget", ExpandEnumAsExecs = ApplySuccessType))
	static FActiveGameplayEffectHandle BP_ApplyGameplayEffectSpecToTarget(const FGameplayEffectSpecHandle& SpecHandle,
		AActor* TargetActor, EKitsuneSuccessType& ApplySuccessType);

	/***  更新MotionWarping目标   `BC@` ***/
	UFUNCTION(BlueprintCallable)
	void UpdateWarpingTarget() const;

	/***  Motion Warping   `BC@` ***/
	UPROPERTY(EditDefaultsOnly, Category = "MotionWarping")
	bool bMotionWarpingEnable = false;

	UPROPERTY(EditDefaultsOnly, Category = "MotionWarping", meta = (EditCondition = bMotionWarpingEnable, EditConditionHides = bMotionWarpingEnable))
	FName TargetName = NAME_None;
	
	UPROPERTY(EditDefaultsOnly, Category = "MotionWarping", meta = (EditCondition = bMotionWarpingEnable, EditConditionHides = bMotionWarpingEnable))
	float MaxWarpingDist = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Kitsune | Policy")
	EKitsuneAbilityActivationPolicy ActivationPolicy = EKitsuneAbilityActivationPolicy::OnTriggered;

	UPROPERTY(EditDefaultsOnly, Category = "Kitsune | Info")
	TObjectPtr<UTexture2D> AbilityTriggerKeyIcon;
	
	UPROPERTY(EditDefaultsOnly, Category = "Kitsune | Info")
	TObjectPtr<UTexture2D> AbilityIcon;
	
	UPROPERTY(EditDefaultsOnly, Category = "Kitsune | Info")
	FString DisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "Kitsune | Info", meta = (Categories = "Player.Cooldown"))
	FGameplayTag CooldownTag = FGameplayTag::EmptyTag;

	UPROPERTY(EditDefaultsOnly, Category = "Kitsune | Info")
	int32 SlotIndex = INDEX_NONE;
	
};
