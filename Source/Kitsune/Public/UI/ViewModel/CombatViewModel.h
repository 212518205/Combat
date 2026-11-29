#pragma once

#include "CoreMinimal.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "CombatViewModel.generated.h"

class AWeaponBase;
class UKitsuneCombatComponent;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWeaponChangedDelegate);

/**
 *
 */
UCLASS()
class KITSUNE_API UCombatViewModel : public UViewModelBase
{
	GENERATED_BODY()

public:
	virtual bool CanCreateFor(const FViewModelHostInfo& HostInfo) const override;
	
	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnWeaponChangedDelegate OnWeaponChanged;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | WeaponIcon")
	TSoftObjectPtr<UTexture2D> WeaponIcon;

protected:
	virtual UObject* ResolveSource() const override;

	virtual void OnBind(UObject* Source) override;
	virtual void OnSync(UObject* Source) override;
	virtual void OnSourceLost() override; 

private:
	void HandleCurrentWeaponChanged(AWeaponBase* NewWeapon);

	TWeakObjectPtr<UKitsuneCombatComponent> CachedComp;
};
