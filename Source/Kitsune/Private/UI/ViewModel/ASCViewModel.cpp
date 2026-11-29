#include "UI/ViewModel/ASCViewModel.h"

#include "AbilitySystemInterface.h"
#include "AbilitySystem/KitsuneAbilitySystemComponent.h"
#include "AbilitySystem/KitsuneAttributeSet.h"
#include "AbilitySystem/Abilities/KitsuneGameplayAbility.h"
#include "GameplayTag/KitsuneGameplayTag.h"

namespace
{
	bool IsShowableInAbilityBar(const UKitsuneGameplayAbility* Ability)
	{
		return Ability && Ability->AbilityTypeTag != KitsuneGameplayTags::Ability_Type_Hidden;
	}

	FAbilityUIData MakeAbilityUIData(const UKitsuneGameplayAbility* Ability)
	{
		FAbilityUIData Data;

		if (!Ability) return Data;

		Data.DisplayName = Ability->GetDisplayName();
		Data.Icon = Ability->GetAbilityIcon();
		Data.AbilityTriggerKeyIcon = Ability->GetAbilityTriggerKeyIcon();
		Data.CooldownTag = Ability->GetCooldownTag();
		Data.SlotIndex = Ability->GetSlotIndex();

		return Data;
	}
}

bool UASCViewModel::CanCreateFor(const FViewModelHostInfo& HostInfo) const
{
	return IsValid(HostInfo.Host.Get()) && HostInfo.bHasASC;
}

UObject* UASCViewModel::ResolveSource() const
{
	AActor* Owner = GetOwnerActor();
	if (!IsValid(Owner)) return nullptr;

	if (const IAbilitySystemInterface* ASI = Cast<IAbilitySystemInterface>(Owner))
	{
		if (UKitsuneAbilitySystemComponent* ASC = Cast<UKitsuneAbilitySystemComponent>(ASI->GetAbilitySystemComponent()))
		{
			return ASC;
		}
	}

	return Owner->FindComponentByClass<UKitsuneAbilitySystemComponent>();
}

bool UASCViewModel::FindAbilityBySlot(const int32 SlotIndex, FAbilityUIData& OutData) const
{
	for (const FAbilityUIData& Entry : AbilityUIData)
	{
		if (Entry.SlotIndex == SlotIndex)
		{
			OutData = Entry;
			return true;
		}
	}

	return false;
}

bool UASCViewModel::IsCooldownActive(const FGameplayTag& CooldownTag) const
{
	const UKitsuneAbilitySystemComponent* ASC = CachedASC.Get();
	return CooldownTag.IsValid() && IsValid(ASC) && ASC->HasMatchingGameplayTag(CooldownTag);
}

bool UASCViewModel::GetCooldownInfo(const FGameplayTag& CooldownTag, float& OutRemainingTime,
	float& OutDuration) const
{
	OutRemainingTime = 0.f;
	OutDuration = 0.f;

	const UKitsuneAbilitySystemComponent* ASC = CachedASC.Get();
	if (!CooldownTag.IsValid() || !IsValid(ASC))
	{
		return false;
	}

	const FGameplayEffectQuery Query =
		FGameplayEffectQuery::MakeQuery_MatchAnyOwningTags(FGameplayTagContainer(CooldownTag));

	const TArray<TPair<float, float>> TimeRemainingAndDuration =
		ASC->GetActiveEffectsTimeRemainingAndDuration(Query);

	bool bFound = false;
	for (const TPair<float, float>& Pair : TimeRemainingAndDuration)
	{
		if (Pair.Key <= 0.f)
		{
			continue;
		}

		if (!bFound || Pair.Key > OutRemainingTime)
		{
			OutRemainingTime = Pair.Key;
			OutDuration = Pair.Value;
			bFound = true;
		}
	}

	return bFound;
}

void UASCViewModel::OnBind(UObject* Source)
{
	UKitsuneAbilitySystemComponent* ASC = Cast<UKitsuneAbilitySystemComponent>(Source);
	if (!IsValid(ASC))return;

	BindAttributeDelegates(ASC, true);

	ASC->OnAbilityNumChanged.AddWeakLambda(this,
		[this](FGameplayAbilitySpec, EAbilityChangeType)
		{
			RebuildAbilityUIData();
			OnAbilityChanged.Broadcast();
		});
}

void UASCViewModel::OnSync(UObject* Source) 
{
	UKitsuneAbilitySystemComponent* ASC = Cast<UKitsuneAbilitySystemComponent>(Source);
	if (!IsValid(ASC)) return;

	CachedASC = ASC;

	Health = ASC->GetNumericAttribute(UKitsuneAttributeSet::GetHealthAttribute());
	MaxHealth = ASC->GetNumericAttribute(UKitsuneAttributeSet::GetMaxHealthAttribute());
	Stamina = ASC->GetNumericAttribute(UKitsuneAttributeSet::GetStaminaAttribute());
	MaxStamina = ASC->GetNumericAttribute(UKitsuneAttributeSet::GetMaxStaminaAttribute());
	Vigor = ASC->GetNumericAttribute(UKitsuneAttributeSet::GetVigorAttribute());
	MaxVigor = ASC->GetNumericAttribute(UKitsuneAttributeSet::GetMaxVigorAttribute());

	RebuildAbilityUIData();

	BroadcastVitalDelegates();
}

void UASCViewModel::OnSourceLost()
{	
	if (UKitsuneAbilitySystemComponent* ASC = CachedASC.Get(); IsValid(ASC))
	{
		BindAttributeDelegates(ASC, false);

		ASC->OnAbilityNumChanged.RemoveAll(this);
	}

	CachedASC.Reset();
}

void UASCViewModel::BindAttributeDelegates(UKitsuneAbilitySystemComponent* ASC, const bool bBind)
{
	if (!IsValid(ASC)) return;

	using FAttributeGetter = FGameplayAttribute (*)();
	using FAttributeHandler = void (UASCViewModel::*)(const FOnAttributeChangeData&);

	struct FAttributeBinding
	{
		FAttributeGetter Getter;
		FAttributeHandler Handler;
	};

	static const FAttributeBinding Bindings[] =
	{
		{&UKitsuneAttributeSet::GetHealthAttribute,      &UASCViewModel::HandleHealthChanged},
		{&UKitsuneAttributeSet::GetMaxHealthAttribute,   &UASCViewModel::HandleHealthChanged},
		{&UKitsuneAttributeSet::GetStaminaAttribute,     &UASCViewModel::HandleStaminaChanged},
		{&UKitsuneAttributeSet::GetMaxStaminaAttribute,  &UASCViewModel::HandleStaminaChanged},
		{&UKitsuneAttributeSet::GetVigorAttribute,       &UASCViewModel::HandleVigorChanged},
		{&UKitsuneAttributeSet::GetMaxVigorAttribute,    &UASCViewModel::HandleVigorChanged},
		{&UKitsuneAttributeSet::GetDamageTakenAttribute, &UASCViewModel::HandleTakenDamageChanged},
	};

	for (const auto& [Getter, Handler] : Bindings)
	{
		FOnGameplayAttributeValueChange& Delegate =
			ASC->GetGameplayAttributeValueChangeDelegate(Getter());

		if (bBind)
		{
			Delegate.AddUObject(this, Handler);
		}
		else
		{
			Delegate.RemoveAll(this);
		}
	}
}

void UASCViewModel::UpdateVitalPair(const FOnAttributeChangeData& Data, const FGameplayAttribute& MaxAttribute,
                                    float& Value, float& MaxValue, const FOnAttributeChangedDelegate& Delegate)
{
	if (Data.Attribute == MaxAttribute)
	{
		MaxValue = Data.NewValue;
	}
	else
	{
		Value = Data.NewValue;
	}

	Delegate.Broadcast();
}

void UASCViewModel::BroadcastVitalDelegates()
{
	OnHealthPercentChanged.Broadcast();
	OnStaminaPercentChanged.Broadcast();
	OnVigorPercentChanged.Broadcast();
	OnTakenDamageChanged.Broadcast();
}

void UASCViewModel::HandleHealthChanged(const FOnAttributeChangeData& Data)
{
	UpdateVitalPair(Data, UKitsuneAttributeSet::GetMaxHealthAttribute(), Health, MaxHealth,
	                OnHealthPercentChanged);
}

void UASCViewModel::HandleStaminaChanged(const FOnAttributeChangeData& Data)
{
	UpdateVitalPair(Data, UKitsuneAttributeSet::GetMaxStaminaAttribute(), Stamina, MaxStamina,
	                OnStaminaPercentChanged);
}

void UASCViewModel::HandleVigorChanged(const FOnAttributeChangeData& Data)
{
	UpdateVitalPair(Data, UKitsuneAttributeSet::GetMaxVigorAttribute(), Vigor, MaxVigor,
	                OnVigorPercentChanged);
}

void UASCViewModel::HandleTakenDamageChanged(const FOnAttributeChangeData& Data)
{
	TakenDamage = Data.NewValue;
	OnTakenDamageChanged.Broadcast();
}


void UASCViewModel::RebuildAbilityUIData()
{
	AbilityUIData.Reset();

	const UKitsuneAbilitySystemComponent* ASC = CachedASC.Get();
	if (!IsValid(ASC)) return;

	for (const FGameplayAbilitySpec& Spec : ASC->GetActivatableAbilities())
	{
		const UKitsuneGameplayAbility* Ability = Cast<UKitsuneGameplayAbility>(Spec.Ability);
		if (!IsShowableInAbilityBar(Ability)) continue;

		if (Ability->GetSlotIndex() == INDEX_NONE) continue;

		AbilityUIData.Add(MakeAbilityUIData(Ability));
	}

	AbilityUIData.Sort([](const FAbilityUIData& A, const FAbilityUIData& B)
	{
		return A.SlotIndex < B.SlotIndex;
	});
}
