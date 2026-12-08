
#include "Component/Combat/KitsuneCombatComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Actor/Weapon/WeaponBase.h"
#include "Characters/KitsuneCharacter.h"
#include "Components/BoxComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/Pawn.h"

void UKitsuneCombatComponent::RegisterCarriedWeapon_Implementation(AWeaponBase* NewWeapon, const bool bRegisterAndEquip)
{
	if (NewWeapon)
	{
		CarriedWeapons.Add(NewWeapon);

		NewWeapon->WeaponBeginOverlap.BindUObject(this, &ThisClass::OnHitTargetActor);
		NewWeapon->WeaponEndOverlap.BindUObject(this, &ThisClass::OnPulledFromTargetActor);

		if (const ACharacterBase* CharacterBase = Cast<ACharacterBase>(GetOwningPawn())) {
			NewWeapon->GiveWeaponInitialAbilityToASC(CharacterBase->GetAbilitySystemComponent());
		}
		if (bRegisterAndEquip)
		{
			SetCurrentWeapon(NewWeapon->WeaponTag);
		}
	}
}

UKitsuneCombatComponent::UKitsuneCombatComponent()
{
	SetIsReplicatedByDefault(true);
}

AWeaponBase* UKitsuneCombatComponent::FindWeaponByTag(const FGameplayTag& WeaponTag) const
{
	const TObjectPtr<AWeaponBase>* FoundWeapon = CarriedWeapons.FindByPredicate(
		[&WeaponTag](const TObjectPtr<AWeaponBase>& Weapon)
		{
			return Weapon && Weapon->WeaponTag == WeaponTag;
		});

	return FoundWeapon ? *FoundWeapon : nullptr;
}

AWeaponBase* UKitsuneCombatComponent::GetCurrentCarriedWeapon() const
{
	if (CurrentWeaponTag.IsValid())
	{
		return FindWeaponByTag(CurrentWeaponTag);
	}
	return nullptr;
}

void UKitsuneCombatComponent::SetCurrentWeapon_Implementation(const FGameplayTag& WeaponTag)
{
	ACharacterBase* OwningCharacter = Cast<ACharacterBase>(GetOwningPawn());
	if (!OwningCharacter)
	{
		return;
	}

	if (const AWeaponBase* LastWeapon = GetCurrentCarriedWeapon())
	{
		LastWeapon->UnequipWeaponFromCharacter(OwningCharacter);
	}

	FCharacterProperties NewProperties;
	if (const UDataAssetStartDataBase* InitialData = OwningCharacter->GetInitialInfoData())
	{
		NewProperties = InitialData->CharacterProperties;
	}

	if (const AWeaponBase* CurrentFoundWeapon = FindWeaponByTag(WeaponTag))
	{
		CurrentFoundWeapon->EquipWeaponToCharacter(OwningCharacter);
		NewProperties = CurrentFoundWeapon->GetWeaponCharacterProperties();
	}

	/*** TODO: 改为SetReplicatedProperty... [2026年12月8日 0:24:05 来自`@BC@`] ***/
	// 服务端没有 OnRep，自己应用一次；客户端靠 CurrentWeaponProperties 的复制回调应用
	CurrentWeaponProperties = NewProperties;
	ApplyCharacterProperties(CurrentWeaponProperties);
	
	SetReplicatedProperty(this,CurrentWeaponTag, WeaponTag, &ThisClass::OnRep_CurrentWeaponTag);
}

void UKitsuneCombatComponent::OnRep_CurrentWeaponProperties()
{
	ApplyCharacterProperties(CurrentWeaponProperties);
}

void UKitsuneCombatComponent::ApplyCharacterProperties(const FCharacterProperties& Properties) const
{
	if (ACharacterBase* OwningCharacter = Cast<ACharacterBase>(GetOwningPawn()))
	{
		OwningCharacter->SetCharacterProperties(Properties);
	}
}



void UKitsuneCombatComponent::ToggleWeaponCollision_Implementation(const bool bEnable)
{
	AWeaponBase* ToggledWeapon = GetCurrentCarriedWeapon();
	if (!ToggledWeapon)return;
	if (bEnable)
	{
		ToggledWeapon->GetWeaponBoxCollision()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
	else
	{
		ToggledWeapon->GetWeaponBoxCollision()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		OverlappedActors.Empty();
	}
}

void UKitsuneCombatComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UKitsuneCombatComponent, CurrentWeaponTag, COND_None);
	DOREPLIFETIME_CONDITION(UKitsuneCombatComponent, CarriedWeapons, COND_None);
	DOREPLIFETIME_CONDITION(UKitsuneCombatComponent, CurrentWeaponProperties, COND_OwnerOnly);
}

// ReSharper disable CppMemberFunctionMayBeConst
void UKitsuneCombatComponent::OnRep_CurrentWeaponTag(const FGameplayTag& OldValue)
// ReSharper restore CppMemberFunctionMayBeConst
{
	AWeaponBase* CurrentWeapon = GetCurrentCarriedWeapon();
	if (!GetOwningPawn()->IsA(AKitsuneCharacter::StaticClass()))return;
	if (!GetOwningPawn()->IsLocallyControlled())return;
	
	OnCurrentWeaponChanged.Broadcast(CurrentWeapon);
}


void UKitsuneCombatComponent::OnHitTargetActor(AActor* HitActor)
{

}

void UKitsuneCombatComponent::OnPulledFromTargetActor(AActor* InteractedActor)
{
}
