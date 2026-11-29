
#include "FunctionLibrary/KitsuneFunctionLibrary.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GenericTeamAgentInterface.h"
#include "AbilitySystem/KitsuneAbilitySystemComponent.h"
#include "FunctionLibrary/KitsuneTeamStatics.h"
#include "Interfaces/PawnCombatInterface.h"

void UKitsuneFunctionLibrary::AddGameplayTagToActorIfNone(AActor* TargetActor, const FGameplayTag ActorTag)
{
	// [KS-CRASH-FIX] FrontEnd / Pawn 尚未生成时 TargetActor 为空，ASC 取出为 nullptr，
	// 原写法直接 TargetASC-> 会 EXCEPTION_ACCESS_VIOLATION（读 offset 0x170）
	UKitsuneAbilitySystemComponent* TargetASC = NativeGetKitsuneASCFromActor(TargetActor);
	if (!TargetASC) return;

	if (!TargetASC->HasMatchingGameplayTag(ActorTag))
	{
		TargetASC->AddLooseGameplayTag(ActorTag);
	}
}

void UKitsuneFunctionLibrary::TryRemoveGameplayTagFromActor(AActor* TargetActor, const FGameplayTag ActorTag)
{
	// [KS-CRASH-FIX] 同上：TargetActor 为空时 ASC 为 nullptr，必须提前返回
	UKitsuneAbilitySystemComponent* TargetASC = NativeGetKitsuneASCFromActor(TargetActor);
	if (!TargetASC) return;

	if (TargetASC->HasMatchingGameplayTag(ActorTag))
	{
		TargetASC->RemoveLooseGameplayTag(ActorTag);
	}
}

bool UKitsuneFunctionLibrary::NativeDoesActorHaveTag(AActor* TargetActor, const FGameplayTag CheckedTag)
{
	// [KS-CRASH-FIX] 同上：TargetActor 为空时 ASC 为 nullptr，按"没有该 Tag"处理
	UKitsuneAbilitySystemComponent* TargetASC = NativeGetKitsuneASCFromActor(TargetActor);
	if (!TargetASC) return false;

	return TargetASC->HasMatchingGameplayTag(CheckedTag);
}

bool UKitsuneFunctionLibrary::BP_DoesActorHaveTag(AActor* TargetActor, const FGameplayTag CheckedTag, bool& OutCheckResult)
{
	OutCheckResult = NativeDoesActorHaveTag(TargetActor, CheckedTag);

	return OutCheckResult;
}

UKitsuneCombatComponent* UKitsuneFunctionLibrary::NativeGetKitsuneCombatComponentFromActor(AActor* Actor)
{
	if (!Actor)return nullptr;
	const IPawnCombatInterface* CombatInterface = Cast<IPawnCombatInterface>(Actor);
	return CombatInterface ? CombatInterface->GetKitsuneCombatComponent() : nullptr;
}

UKitsuneCombatComponent* UKitsuneFunctionLibrary::BP_GetKitsuneCombatComponentFromActor(AActor* Actor,
	EKitsuneValidType& OutValidType)
{
	UKitsuneCombatComponent* KitsuneCombatComponent = NativeGetKitsuneCombatComponentFromActor(Actor);

	OutValidType = KitsuneCombatComponent ? EKitsuneValidType::Valid : EKitsuneValidType::Invalid;

	return KitsuneCombatComponent;
}

UKitsuneAbilitySystemComponent* UKitsuneFunctionLibrary::NativeGetKitsuneASCFromActor(AActor* OwningActor)
{
	return Cast<UKitsuneAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(OwningActor));
}

UKitsuneAbilitySystemComponent* UKitsuneFunctionLibrary::BP_GetKitsuneAbilitySystemComponentFromActor(
	AActor* OwningActor, EKitsuneValidType& OutValidType)
{
	UKitsuneAbilitySystemComponent* KitsuneAbilitySystemComponent = NativeGetKitsuneASCFromActor(OwningActor);
	OutValidType = KitsuneAbilitySystemComponent ? EKitsuneValidType::Valid : EKitsuneValidType::Invalid;

	return KitsuneAbilitySystemComponent;
}

bool UKitsuneFunctionLibrary::NativeCheckHitResult(const float HitChance)
{
	return FMath::RandRange(1, 100) < HitChance;
}

void UKitsuneFunctionLibrary::BP_CheckHitResult(const float HitChance, bool& OutHitResult)
{
	OutHitResult = NativeCheckHitResult(HitChance);
}

bool UKitsuneFunctionLibrary::IsHostileToActor(AActor* QueryActor, AActor* TargetActor)
{
	check(QueryActor && TargetActor);

	return UKitsuneTeamStatics::GetAttitude(QueryActor, TargetActor) == ETeamAttitude::Hostile;
}
