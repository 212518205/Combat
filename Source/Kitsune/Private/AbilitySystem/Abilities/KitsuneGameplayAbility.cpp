#include "AbilitySystem/Abilities/KitsuneGameplayAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "MotionWarpingComponent.h"
#include "Component/Combat/KitsuneCombatComponent.h"
#include "Component/Combat/PlayerCombatComponent.h"

UKitsuneCombatComponent* UKitsuneGameplayAbility::GetPawnCombatComponentFromActorInfo() const
{
	return GetAvatarActorFromActorInfo()->FindComponentByClass<UKitsuneCombatComponent>();
}

void UKitsuneGameplayAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo,
                                            const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);

	if (ActivationPolicy==EKitsuneAbilityActivationPolicy::OnGiven)
	{
		if (ActorInfo && !Spec.IsActive())
		{
			if (ActorInfo->AbilitySystemComponent->GetOwnerActor()->HasAuthority())
			{
				ActorInfo->AbilitySystemComponent->TryActivateAbility(Spec.Handle);
			}
		}
	}
}

AActor* UKitsuneGameplayAbility::K2_GetAvatarActor(const TSubclassOf<AActor> OwnerClass, bool& OutBool) const
{
	const AActor* AvatarActor = GetAvatarActorFromActorInfo();
	OutBool = OwnerClass && IsValid(AvatarActor) && AvatarActor->IsA(OwnerClass);
	return OutBool ? const_cast<AActor*>(AvatarActor) : nullptr;
}

void UKitsuneGameplayAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                              const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                              const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (bMotionWarpingEnable)
	{
		UpdateWarpingTarget();
	}
}

void UKitsuneGameplayAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
                                         const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
                                         bool bReplicateEndAbility, bool bWasCancelled)
{
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);

	if (ActivationPolicy==EKitsuneAbilityActivationPolicy::OnGiven)
	{
		if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
		{
			if (ActorInfo->AbilitySystemComponent->GetOwnerActor()->HasAuthority())
			{
				ActorInfo->AbilitySystemComponent->ClearAbility(Handle);
			}
		}
	}
}

FGameplayEffectSpecHandle UKitsuneGameplayAbility::MakeDamageEffectSpecHandle(
	const TSubclassOf<UGameplayEffect> EffectClass, const FGameplayTag AttackType, const float AttackPowerMultiplier) const
{
	check(EffectClass);

	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	FGameplayEffectContextHandle EffectContextHandle = AbilitySystemComponent->MakeEffectContext();
	EffectContextHandle.SetAbility(this);
	EffectContextHandle.AddSourceObject(GetAvatarActorFromActorInfo());
	EffectContextHandle.AddInstigator(GetAvatarActorFromActorInfo(), GetAvatarActorFromActorInfo());

	FGameplayEffectSpecHandle EffectSpecHandle = AbilitySystemComponent->MakeOutgoingSpec(
		EffectClass,
		GetAbilityLevel(),
		EffectContextHandle
	);

	EffectSpecHandle.Data->SetSetByCallerMagnitude(AttackType, AttackPowerMultiplier);
	return EffectSpecHandle;
}

FActiveGameplayEffectHandle UKitsuneGameplayAbility::NativeApplyGameplayEffectSpecToTarget(
	const FGameplayEffectSpecHandle& SpecHandle,
	AActor* TargetActor)
{
	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);

	check(TargetASC && SpecHandle.IsValid())

	return TargetASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data, TargetASC);
}

FActiveGameplayEffectHandle UKitsuneGameplayAbility::BP_ApplyGameplayEffectSpecToTarget(
	const FGameplayEffectSpecHandle& SpecHandle, AActor* TargetActor, EKitsuneSuccessType& ApplySuccessType)
{
	const FActiveGameplayEffectHandle ActiveEffectHandle = NativeApplyGameplayEffectSpecToTarget(SpecHandle, TargetActor);

	ApplySuccessType = ActiveEffectHandle.IsValid() ? EKitsuneSuccessType::Successful : EKitsuneSuccessType::Failed;

	return ActiveEffectHandle;
}

void UKitsuneGameplayAbility::UpdateWarpingTarget() const
{
	UMotionWarpingComponent* MotionWarpingComp = GetAvatarActorFromActorInfo()->FindComponentByClass<UMotionWarpingComponent>();
	const UPlayerCombatComponent* CombatComp = GetAvatarActorFromActorInfo()->FindComponentByClass<UPlayerCombatComponent>();
	
	if (!MotionWarpingComp || !CombatComp)
	{
		Debug::Print(TEXT("AvatarActor 无Combat组件或MotionWarping组件"));
		return;
	}
	MotionWarpingComp->RemoveAllWarpTargets();
	if (const AActor* TargetActor = CombatComp->GetCurrentLockActor();
		TargetActor && FVector::Dist(GetAvatarActorFromActorInfo()->GetActorLocation(), TargetActor->GetActorLocation()) < MaxWarpingDist)
	{
		MotionWarpingComp->AddOrUpdateWarpTarget(FMotionWarpingTarget(TargetName, TargetActor->GetActorTransform()));
	}
}


