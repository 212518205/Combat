// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "DataAssetStartDataBase.generated.h"

class UGameplayEffect;
class UGameplayAbility;
class UAbilitySystemComponent;

USTRUCT(BlueprintType)
struct FAbilityInfo
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<UGameplayAbility> AbilityClass;

	UPROPERTY(EditDefaultsOnly, meta = (Categories = "InputTag"))
	FGameplayTag AbilityTag = FGameplayTag();
};


/**
 * 朝向策略。UCharacterMovementComponent::PhysicsRotation 里 bOrientRotationToMovement 优先于
 * bUseControllerDesiredRotation，两个 bool 同时为 true 会让「跟镜头」静默失效；
 * 用枚举表达唯一合法组合，避免配置层面配出互斥状态。
 */
UENUM(BlueprintType)
enum class EKitsuneRotationMode : uint8
{
	/** 朝向跟加速度方向，角色永远面朝移动方向 */
	OrientToMovement UMETA(DisplayName = "Orient To Movement"),

	/** 朝向平滑转向控制器（镜头）朝向，配合侧移动画 */
	OrientToController UMETA(DisplayName = "Orient To Controller"),

	/** 朝向瞬时对齐控制器（镜头）朝向，无平滑 */
	OrientToControllerHard UMETA(DisplayName = "Orient To Controller (Hard)"),
};

USTRUCT(BlueprintType)
struct FCharacterProperties
{
	GENERATED_BODY()
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float MaxWalkSpeed = 300.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	EKitsuneRotationMode RotationMode = EKitsuneRotationMode::OrientToController;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (ClampMin = "0.0"))
	float RotationRateYaw = 400.f;

	bool operator==(const FCharacterProperties& Other) const
	{
		return FMath::IsNearlyEqual(MaxWalkSpeed, Other.MaxWalkSpeed)
			&& RotationMode == Other.RotationMode
			&& FMath::IsNearlyEqual(RotationRateYaw, Other.RotationRateYaw);
	}

	bool operator!=(const FCharacterProperties& Other) const { return !(*this == Other); }
};

/**
 *
 */
UCLASS()
class KITSUNE_API UDataAssetStartDataBase : public UDataAsset
{
	GENERATED_BODY()

public:
	/*** `@BC`   Description: 初始化初始能力   `BC@` ***/
	virtual void InitAbilityAndEffectToASC(UAbilitySystemComponent* InTargetASC, int32 AbilityLevel);
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Character")
	FCharacterProperties CharacterProperties;

protected:
	/*** `@BC`   Description: 初始能力   `BC@` ***/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability", meta = (ForceInlineRow, Categories = "InputTag.WeaponAbility"))
	TArray<FAbilityInfo> OwningAbilities;

	static void GrantAbilitiesToASC(UAbilitySystemComponent* TargetASC,TArray<FAbilityInfo>& UnassignedAbilities, int32 AbilityLevel);

	/*** `@BC`   Description: 初始属性   `BC@` ***/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	TArray<TSoftClassPtr<UGameplayEffect>> DefaultGameplayEffects;

	static void ApplyGameplayEffectToASC(UAbilitySystemComponent* TargetASC,TArray<TSoftClassPtr<UGameplayEffect>>& UnassignedEffect, int32 EffectLevel);


	/*** `@BC`   描述: 依据此父标签移除此在ASC中的能力   `BC@` ***/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ability", meta = (Categories = "InputTag.WeaponAbility"))
	FGameplayTag AbilityParentTag = FGameplayTag();
};
