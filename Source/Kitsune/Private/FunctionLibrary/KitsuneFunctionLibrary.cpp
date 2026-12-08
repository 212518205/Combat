
#include "FunctionLibrary/KitsuneFunctionLibrary.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GenericTeamAgentInterface.h"
#include "AbilitySystem/KitsuneAbilitySystemComponent.h"
#include "FunctionLibrary/KitsuneTeamStatics.h"
#include "Interfaces/PawnCombatInterface.h"

void UKitsuneFunctionLibrary::AddGameplayTagToActorIfNone(AActor* TargetActor, const FGameplayTag ActorTag)
{
	UKitsuneAbilitySystemComponent* TargetASC = NativeGetKitsuneASCFromActor(TargetActor);
	if (!TargetASC || !ActorTag.IsValid()) return;

	if (TargetASC->HasMatchingGameplayTag(ActorTag)) return;

	TargetASC->AddLooseGameplayTag(ActorTag);
	if (TargetASC->IsOwnerActorAuthoritative())
	{
		TargetASC->AddReplicatedLooseGameplayTag(ActorTag);
	}
}

void UKitsuneFunctionLibrary::TryRemoveGameplayTagFromActor(AActor* TargetActor, const FGameplayTag ActorTag)
{
	UKitsuneAbilitySystemComponent* TargetASC = NativeGetKitsuneASCFromActor(TargetActor);
	if (!TargetASC || !ActorTag.IsValid()) return;

	if (!TargetASC->HasMatchingGameplayTag(ActorTag)) return;

	TargetASC->RemoveLooseGameplayTag(ActorTag);
	if (TargetASC->IsOwnerActorAuthoritative())
	{
		TargetASC->RemoveReplicatedLooseGameplayTag(ActorTag);
	}
}

bool UKitsuneFunctionLibrary::NativeDoesActorHaveTag(AActor* TargetActor, const FGameplayTag CheckedTag)
{
	const UKitsuneAbilitySystemComponent* TargetASC = NativeGetKitsuneASCFromActor(TargetActor);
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

// @BC 全项目唯一的中文错误映射：C++ 里只传 code，蓝图在显示前调这里；乱码只查这一个函数。
FString UKitsuneFunctionLibrary::ErrorToUser(const FString& Error)
{
	if (Error.IsEmpty()) return TEXT("网络异常，请稍后重试");

	// 分配 / 准入
	if (Error == TEXT("capacity_full"))  return TEXT("服务器已满，请稍后重试");
	if (Error == TEXT("account_banned")) return TEXT("账号已被封禁");
	if (Error == TEXT("travel_timeout")) return TEXT("连接超时，请稍后重试");

	// 会话失效
	if (Error == TEXT("missing_token") || Error == TEXT("wrong_token_type") ||
		Error == TEXT("token_expired") || Error == TEXT("no_account") ||
		Error == TEXT("not_logged_in"))
	{
		return TEXT("登录已过期，请重新登录");
	}

	// 注册 / 登录表单
	if (Error == TEXT("bad_credentials"))       return TEXT("邮箱或密码不正确");
	if (Error == TEXT("email_exists"))          return TEXT("该邮箱已注册");
	if (Error == TEXT("invalid_email"))         return TEXT("邮箱格式不正确");
	if (Error == TEXT("password_too_short"))    return TEXT("密码至少 6 位");
	if (Error == TEXT("display_name_too_long")) return TEXT("昵称过长");

	// 其余（http_500 / bad_json_xxx / network_error / instance_dead …）细节只进日志
	return TEXT("网络异常，请稍后重试");
}
