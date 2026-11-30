#include "Actor/Weapon/WeaponBase.h"

#include "Actor/Weapon/DataAssetStartDataWeapon.h"
#include "Characters/KitsuneCharacter.h"
#include "Components/BoxComponent.h"
#include "FunctionLibrary/KitsuneFunctionLibrary.h"

AWeaponBase::AWeaponBase()
{
	PrimaryActorTick.bCanEverTick = false;

	bReplicates = true;

	ItemOverlapBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ItemOverlapBox"));
	ItemOverlapBox->SetupAttachment(GetRootComponent());
	ItemOverlapBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ItemOverlapBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnWeaponBeginOverlap);
	ItemOverlapBox->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::OnWeaponEndOverlap);
}

void AWeaponBase::EquipWeaponToCharacter(ACharacterBase* TargetCharacter) const
{
	WeaponDataInfo->GiveAbilitiesToASC(TargetCharacter->GetAbilitySystemComponent(), WeaponLevel);
	WeaponDataInfo->ModifyCharacterData(TargetCharacter);
}

void AWeaponBase::GiveWeaponInitialAbilityToASC(UAbilitySystemComponent* TargetASC) const
{
	WeaponDataInfo->GiveWeaponInitialAbilityToASC(TargetASC);
}

void AWeaponBase::OnWeaponBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{

	if (!HasAuthority()) return;

	APawn* WeaponPawn = GetInstigator<APawn>();
	if (!WeaponPawn)
	{
		UE_LOG(LogTemp, Verbose, TEXT("[Weapon] %s overlap 起手时无持有者，忽略"), *GetName());
		return;
	}

	if (APawn* HitPawn = Cast<APawn>(OtherActor))
	{
		if (UKitsuneFunctionLibrary::IsHostileToActor(WeaponPawn, HitPawn))
		{
			WeaponBeginOverlap.ExecuteIfBound(HitPawn);
		}
	}
}

void AWeaponBase::OnWeaponEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority()) return;

	APawn* WeaponPawn = GetInstigator<APawn>();
	if (!WeaponPawn) return;

	if (APawn* HitPawn = Cast<APawn>(OtherActor))
	{
		if (UKitsuneFunctionLibrary::IsHostileToActor(WeaponPawn, HitPawn))
		{
			WeaponEndOverlap.ExecuteIfBound(HitPawn);
		}
	}
}

void AWeaponBase::UnequipWeaponFromCharacter(ACharacterBase* TargetCharacter) const
{
	WeaponDataInfo->ClearAbilitiesFromASC(TargetCharacter->GetAbilitySystemComponent());
	WeaponDataInfo->ResetCharacterData(TargetCharacter);
}
