// Fill out your copyright notice in the Description page of Project Settings.

#include "AbilitySystem/Abilities/KitsuneToggleAbility.h"
#include "AbilitySystemComponent.h"

void UKitsuneToggleAbility::OnGiveAbility(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnGiveAbility(ActorInfo, Spec);
	
	if (!ActorInfo || !ActorInfo->AbilitySystemComponent.IsValid() || !ToggleStateTag.IsValid())return;

	if (UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get())
	{
		ToggleTagEventHandle = ASC->RegisterGameplayTagEvent(ToggleStateTag, EGameplayTagEventType::NewOrRemoved).
		AddUObject(this, &ThisClass::HandleToggleTagChanged);
	}
	
	if (IsToggleOn())
	{
		HandleToggleStateChanged(true);
		OnToggleStateChanged(true);
	}
}

void UKitsuneToggleAbility::OnRemoveAbility(const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilitySpec& Spec)
{
	if (!ActorInfo || !ActorInfo->AbilitySystemComponent.IsValid() || !ToggleStateTag.IsValid())return;

	if (UAbilitySystemComponent* ASC = ActorInfo->AbilitySystemComponent.Get())
	{
		ASC->UnregisterGameplayTagEvent(ToggleTagEventHandle, ToggleStateTag, EGameplayTagEventType::NewOrRemoved);
	}
	
	Super::OnRemoveAbility(ActorInfo, Spec);
}

void UKitsuneToggleAbility::HandleToggleTagChanged(const FGameplayTag NewTag, int32 TagCount)
{
	HandleToggleStateChanged(TagCount > 0);
	OnToggleStateChanged(TagCount > 0);
}

void UKitsuneToggleAbility::HandleToggleStateChanged(const bool bNewState)
{
}

bool UKitsuneToggleAbility::IsToggleOn() const
{
	const UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	return ASC && ToggleStateTag.IsValid() && ASC->HasMatchingGameplayTag(ToggleStateTag);
}

void UKitsuneToggleAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
                                             const FGameplayAbilityActorInfo* ActorInfo,
                                             const FGameplayAbilityActivationInfo ActivationInfo,
                                             const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
	if (!ASC || !ToggleStateTag.IsValid() || !ToggleOnEffect)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	
	if (ASC->IsOwnerActorAuthoritative())
	{
		if (IsToggleOn())
		{
			ASC->RemoveActiveGameplayEffectBySourceEffect(ToggleOnEffect, ASC);
		}
		else
		{
			if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
			{
				EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
				return;
			}
			ASC->ApplyGameplayEffectToSelf(
				ToggleOnEffect->GetDefaultObject<UGameplayEffect>(), GetAbilityLevel(), ASC->MakeEffectContext());
		}
	}
	
	EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
}
