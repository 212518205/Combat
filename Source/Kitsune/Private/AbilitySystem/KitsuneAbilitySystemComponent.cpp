#include "AbilitySystem/KitsuneAbilitySystemComponent.h"
#include "AbilitySystem/Abilities/KitsuneGameplayAbility.h"

#include "Engine/World.h"
#include "TimerManager.h"


void UKitsuneAbilitySystemComponent::OnAbilityInputPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())return;

	for (auto& AbilitySpec : GetActivatableAbilities())
	{
		if (!MatchesInputTag(AbilitySpec, InputTag))continue;

		if (AbilitySpec.IsActive())
		{
			if (AbilitySpec.Ability->bReplicateInputDirectly && !IsOwnerActorAuthoritative())
			{
				ServerSetInputPressed(AbilitySpec.Handle);
			}
			AbilitySpecInputPressed(AbilitySpec);
		}
		else
		{
			TryActivateAbility(AbilitySpec.Handle);
		}
	}
}

void UKitsuneAbilitySystemComponent::OnAbilityInputReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid())return;

	for (FGameplayAbilitySpec& Spec : GetActivatableAbilities())
	{
		if (!MatchesInputTag(Spec, InputTag))continue;
		
		if (Spec.IsActive())
		{
			if (Spec.Ability->bReplicateInputDirectly && !IsOwnerActorAuthoritative())
			{
				ServerSetInputReleased(Spec.Handle);
			}
			AbilitySpecInputReleased(Spec);
		}
	}

}

bool UKitsuneAbilitySystemComponent::TryActivateAbilityByTag(const FGameplayTag ActivateAbilityTag)
{
	check(ActivateAbilityTag.IsValid());

	TArray<FGameplayAbilitySpec*> FoundAbilitySpec;
	GetActivatableGameplayAbilitySpecsByAllMatchingTags(ActivateAbilityTag.GetSingleTagContainer(), FoundAbilitySpec);

	if (!FoundAbilitySpec.IsEmpty())
	{
		const int32 ActivatableAbilityIndex = FMath::RandRange(0, FoundAbilitySpec.Num() - 1);

		if (const FGameplayAbilitySpec* SpecToActive = FoundAbilitySpec[ActivatableAbilityIndex]; !SpecToActive->
			IsActive())
		{
			return TryActivateAbility(SpecToActive->Handle);
		}
	}

	return false;
}

void UKitsuneAbilitySystemComponent::OnGiveAbility(FGameplayAbilitySpec& AbilitySpec)
{
	Super::OnGiveAbility(AbilitySpec);

	const UKitsuneGameplayAbility* Ability = Cast<UKitsuneGameplayAbility>(AbilitySpec.Ability);
	if (!Ability || Ability->AbilityTypeTag == KitsuneGameplayTags::Ability_Type_Hidden) return;

	PendingAbilityNotifications.Add(FPendingAbilityNotification{AbilitySpec, EAbilityChangeType::AddAbility});
	ScheduleAbilityNotificationFlush();
}

void UKitsuneAbilitySystemComponent::OnRemoveAbility(FGameplayAbilitySpec& AbilitySpec)
{
	Super::OnRemoveAbility(AbilitySpec);

	const UKitsuneGameplayAbility* Ability = Cast<UKitsuneGameplayAbility>(AbilitySpec.Ability);
	if (!Ability || Ability->AbilityTypeTag == KitsuneGameplayTags::Ability_Type_Hidden) return;

	// 此刻 Spec 还躺在 ActivatableAbilities 里（RemoveAtSwap 在后面），只能先记账，不能广播
	PendingAbilityNotifications.Add(FPendingAbilityNotification{AbilitySpec, EAbilityChangeType::RemoveAbility});
	ScheduleAbilityNotificationFlush();
}

void UKitsuneAbilitySystemComponent::ScheduleAbilityNotificationFlush()
{
	if (bAbilityNotificationScheduled) return;

	if (UWorld* World = GetWorld())
	{
		bAbilityNotificationScheduled = true;

		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			FlushPendingAbilityNotifications();
		}));

		return;
	}

	// 世界已经在销毁（退出 PIE / 关卡切换）：直接发，别把通知丢掉
	FlushPendingAbilityNotifications();
}

void UKitsuneAbilitySystemComponent::FlushPendingAbilityNotifications()
{
	bAbilityNotificationScheduled = false;

	const TArray<FPendingAbilityNotification> Notifications = MoveTemp(PendingAbilityNotifications);
	PendingAbilityNotifications.Reset();

	/*** 这里才广播。两个入口：
	 *   ① 事务结束（EndAbilityListBatch）—— 增删已经全部执行完，读到的是最终列表；
	 *   ② 本帧末 —— 给没包事务的散点增删（例如能力自己 EndAbility 里 ClearAbility）收尾。 ***/
	for (const FPendingAbilityNotification& Notification : Notifications)
	{
		OnAbilityNumChanged.Broadcast(Notification.Spec, Notification.Type);
	}
}

bool UKitsuneAbilitySystemComponent::MatchesInputTag(const FGameplayAbilitySpec& Spec, const FGameplayTag& InputTag)
{
	return Spec.GetDynamicSpecSourceTags().HasTagExact(InputTag);
}
