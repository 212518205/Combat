// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "CommonTypes/EnumTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "KitsuneFunctionLibrary.generated.h"

class UKitsuneAbilitySystemComponent;
class UKitsuneCombatComponent;


/**
 * 
 */
UCLASS()
class KITSUNE_API UKitsuneFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/*** `@BC`   描述: Actor 所携带GameplayTag的添加删除查询   `BC@` ***/
	UFUNCTION(BlueprintCallable, Category = "FunctionLibrary")
	static void AddGameplayTagToActorIfNone(AActor* TargetActor, const FGameplayTag ActorTag);

	UFUNCTION(BlueprintCallable, Category = "FunctionLibrary")
	static void TryRemoveGameplayTagFromActor(AActor* TargetActor, const FGameplayTag ActorTag);

	static bool NativeDoesActorHaveTag(AActor* TargetActor, const FGameplayTag CheckedTag);

	UFUNCTION(BlueprintCallable, Category = "FunctionLibrary", meta = (DisplayName = "Does Actor Have Tag", ExpandBoolAsExecs = "OutCheckResult"))
	static bool BP_DoesActorHaveTag(AActor* TargetActor, const FGameplayTag CheckedTag, bool& OutCheckResult);

	/*** `@BC`   描述: Get Component API   `BC@` ***/
	static UKitsuneCombatComponent* NativeGetKitsuneCombatComponentFromActor(AActor* Actor);
	UFUNCTION(BlueprintCallable, Category = "FunctionLibrary",
		meta = (DisplayName = "Get Kitsune Combat Component", ExpandEnumAsExecs = "OutValidType"))
	static UKitsuneCombatComponent* BP_GetKitsuneCombatComponentFromActor(AActor* Actor, EKitsuneValidType& OutValidType);

	static UKitsuneAbilitySystemComponent* NativeGetKitsuneASCFromActor(AActor* OwningActor);
	UFUNCTION(BlueprintPure, Category = "FunctionLibrary",
		meta = (DisplayName = "Get Kitsune Ability System Component", ExpandEnumAsExecs = "OutValidType"))
	static UKitsuneAbilitySystemComponent* BP_GetKitsuneAbilitySystemComponentFromActor(
		AActor* OwningActor, EKitsuneValidType& OutValidType);

	/*** `@BC`   描述: 辅助函数   `BC@` ***/
	static bool NativeCheckHitResult(const float HitChance);
	UFUNCTION(BlueprintPure, Category = "FunctionLibrary",
		meta = (DisplayName = "Check Chance Hit Result", ExpandBoolAsExecs = "OutHitResult"))
	static void BP_CheckHitResult(const float HitChance, bool& OutHitResult);

	UFUNCTION(BlueprintPure, Category = "FunctionLibrary")
	static bool IsHostileToActor(AActor* QueryActor, AActor* TargetActor);

	/*** `@BC`   描述: HTTP/网络错误码 → 玩家文案。全项目唯一一处中文错误映射，显示前调这里   `BC@` ***/
	UFUNCTION(BlueprintPure, Category = "Kitsune|Net")
	static FString ErrorToUser(const FString& Error);

};
