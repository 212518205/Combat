#pragma once

#include "CoreMinimal.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "UI/Types/AbilityUIData.h"
#include "ASCViewModel.generated.h"

class UKitsuneAbilitySystemComponent;
struct FGameplayAbilitySpec;
struct FGameplayAttribute;
struct FOnAttributeChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAttributeChangedDelegate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAbilityChangedDelegate);

/**
 *
 */
UCLASS()
class KITSUNE_API UASCViewModel : public UViewModelBase
{
	GENERATED_BODY()

public:
	virtual bool CanCreateFor(const FViewModelHostInfo& HostInfo) const override;
	
	/***  属性   `BC@` ***/
	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnAttributeChangedDelegate OnHealthPercentChanged;

	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnAttributeChangedDelegate OnStaminaPercentChanged;

	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnAttributeChangedDelegate OnVigorPercentChanged;

	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnAttributeChangedDelegate OnTakenDamageChanged;

	/***  技能   `BC@` ***/
	UPROPERTY(BlueprintAssignable, Category = "ViewModel | Delegate")
	FOnAbilityChangedDelegate OnAbilityChanged;

	int32 GetLocalPlayerLevel() const { return LocalPlayerLevel; }

	bool FindAbilityBySlot(const int32 SlotIndex, FAbilityUIData& OutData) const;

	void BroadcastVitalDelegates();

	UFUNCTION(BlueprintPure, Category = "ViewModel | Ability")
	bool IsCooldownActive(const FGameplayTag& CooldownTag) const;

	UFUNCTION(BlueprintPure, Category = "ViewModel | Ability")
	bool GetCooldownInfo(const FGameplayTag& CooldownTag, float& OutRemainingTime, float& OutDuration) const;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Attribute")
	float Health = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Attribute")
	float MaxHealth = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Attribute")
	float Stamina = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Attribute")
	float MaxStamina = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Attribute")
	float Vigor = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Attribute")
	float MaxVigor = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Attribute")
	float TakenDamage = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "ViewModel | Player")
	int32 LocalPlayerLevel = 20;

	UPROPERTY(BlueprintReadOnly, Category = "ViewModel | Ability")
	TArray<FAbilityUIData> AbilityUIData;
	
protected:
	virtual UObject* ResolveSource() const override;

	virtual void OnBind(UObject* Source) override;
	virtual void OnSync(UObject* Source) override;

	virtual void OnSourceLost() override; 

private:
	void HandleHealthChanged(const FOnAttributeChangeData& Data);
	void HandleStaminaChanged(const FOnAttributeChangeData& Data);
	void HandleVigorChanged(const FOnAttributeChangeData& Data);
	void HandleTakenDamageChanged(const FOnAttributeChangeData& Data);

	void BindAttributeDelegates(UKitsuneAbilitySystemComponent* ASC, bool bBind);

	static void UpdateVitalPair(const FOnAttributeChangeData& Data, const FGameplayAttribute& MaxAttribute,
	                            float& Value, float& MaxValue, const FOnAttributeChangedDelegate& Delegate);

	/***  OnSync辅助函数   `BC@` ***/
	void RebuildAbilityUIData();

	TWeakObjectPtr<UKitsuneAbilitySystemComponent> CachedASC;
};
