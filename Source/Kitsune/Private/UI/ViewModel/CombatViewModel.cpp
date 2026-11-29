#include "UI/ViewModel/CombatViewModel.h"

#include "Actor/Weapon/DataAssetStartDataWeapon.h"
#include "Actor/Weapon/WeaponBase.h"
#include "Component/Combat/KitsuneCombatComponent.h"

void UCombatViewModel::HandleCurrentWeaponChanged(AWeaponBase* NewWeapon)
{
	if (!NewWeapon || !NewWeapon->GetWeaponInfo())
	{
		WeaponIcon.Reset();
	}
	else
	{
		WeaponIcon = NewWeapon->GetWeaponInfo()->WeaponIcon;
	}

	OnWeaponChanged.Broadcast();
}

bool UCombatViewModel::CanCreateFor(const FViewModelHostInfo& HostInfo) const
{
	return HostInfo.bLocallyControlled;
}

UObject* UCombatViewModel::ResolveSource() const
{
	const AActor* Owner = GetOwnerActor();
	if (!IsValid(Owner)) return nullptr;

	return Owner->FindComponentByClass<UKitsuneCombatComponent>();
}

void UCombatViewModel::OnBind(UObject* Source) 
{
	UKitsuneCombatComponent* CombatComp = Cast<UKitsuneCombatComponent>(Source);
	if (!CombatComp)return;
	
	CombatComp->OnCurrentWeaponChanged.AddUObject(this, &ThisClass::HandleCurrentWeaponChanged);
}

void UCombatViewModel::OnSync(UObject* Source) 
{
	UKitsuneCombatComponent* CombatComp = Cast<UKitsuneCombatComponent>(Source);
	if (!CombatComp)return;
	
	CachedComp = CombatComp;
	HandleCurrentWeaponChanged(CombatComp->GetCurrentCarriedWeapon());
}

void UCombatViewModel::OnSourceLost() 
{
	if (UKitsuneCombatComponent* Comp = CachedComp.Get(); IsValid(Comp))
	{
		Comp->OnCurrentWeaponChanged.RemoveAll(this);
	}

	CachedComp.Reset();

}
