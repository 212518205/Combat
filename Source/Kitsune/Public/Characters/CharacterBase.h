// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include"AbilitySystemInterface.h"
#include "GenericTeamAgentInterface.h"
#include "Data/DataAssetStartDataBase.h"
#include "Interfaces/LockableInterface.h"
#include "Interfaces/PawnCombatInterface.h"
#include "CharacterBase.generated.h"

class UKitsuneWidgetComponent;
class UWidgetComponent;
class UMotionWarpingComponent;
class UPlayerCombatComponent;
class UDataAssetStartDataBase;
class UGameplayAbility;
class UGameplayEffect;
class UAbilitySystemComponent;
class UAttributeSet;


UCLASS()
class KITSUNE_API ACharacterBase : public ACharacter, public IAbilitySystemInterface, public IPawnCombatInterface,
                                   public ILockableInterface, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	ACharacterBase();
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/***   ...IAbilitySystemInterface Interface Begin...   ***/
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	/***   ...IAbilitySystemInterface Interface End...     ***/

	/***   ...IPawnCombatInterface Interface Begin...   ***/
	UFUNCTION(BlueprintCallable, Category = "Interface")
	virtual UKitsuneCombatComponent* GetKitsuneCombatComponent() const override { return nullptr; }
	/***   ...IPawnCombatInterface Interface End...     ***/
	
	/***   ...ILockableInterface Interface Begin...   ***/
	virtual void UpdateLockMarkerVisible(const bool bVisible) override;
	/***   ...ILockableInterface Interface End...     ***/
	
	/***   ...IGenericTeamAgentInterface Interface Begin...   ***/
	virtual FGenericTeamId GetGenericTeamId() const override;
	/***   ...IGenericTeamAgentInterface Interface End...     ***/
	
	UAttributeSet* GetAttributeSet() const;
	
	/*** 移动参数（朝向模式/移速/转向速度）不是复制属性，必须两端各自应用一次 ***/
	void SetCharacterProperties(const FCharacterProperties& CharacterProperties);
	UDataAssetStartDataBase* GetInitialInfoData() const { return InitialInfoData; }

protected:	
	UFUNCTION()
	virtual void OnRep_ActorTeamID() {}
	
	virtual void InitAbilityInfo();
	
	/*** TODO: 可以改为KitsuneAbilitySystemComponent类型... [2026年11月17日 23:32:59 来自`@BC@`] ***/
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComp;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component")
	TObjectPtr<UMotionWarpingComponent> MotionWarpingComp;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component | UI")
	TObjectPtr<UKitsuneWidgetComponent> LockMarkerComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component | UI")
	TObjectPtr<UKitsuneWidgetComponent> CharacterStateComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Component | UI")
	TObjectPtr<UKitsuneWidgetComponent> DamagePopupComp;

	UPROPERTY()
	TObjectPtr<UAttributeSet> AttributeSet;

	/*** `@BC`   Description: 初始化角色能力、属性等信息   `BC@` ***/
	UPROPERTY(EditDefaultsOnly, Category = "Initial Info")
	TObjectPtr<UDataAssetStartDataBase> InitialInfoData;

	UPROPERTY(EditDefaultsOnly,BlueprintReadOnly,Category = "Initial Info")
	int32 CharacterLevel = 1;
	
	UPROPERTY(EditDefaultsOnly)
	FName LockMarkerSocketName;
	
	UPROPERTY(ReplicatedUsing = OnRep_ActorTeamID)
	FGenericTeamId ActorTeamID;
};
