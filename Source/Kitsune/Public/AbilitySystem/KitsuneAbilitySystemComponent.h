#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "CommonTypes/EnumTypes.h"
#include "KitsuneAbilitySystemComponent.generated.h"

/**
 * 
 */

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnAbilityNumChanged, FGameplayAbilitySpec, EAbilityChangeType);

UCLASS()
class KITSUNE_API UKitsuneAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()

public:
	/*** `@BC`   描述: 输入触发依据InputTag激活对应能力   `BC@` ***/
	void OnAbilityInputPressed(const FGameplayTag& InputTag);
	void OnAbilityInputReleased(const FGameplayTag& InputTag);

	UFUNCTION(BlueprintCallable, Category = "Trigger")
	bool TryActivateAbilityByTag(FGameplayTag ActivateAbilityTag);
	
	FOnAbilityNumChanged OnAbilityNumChanged;

protected:
	virtual void OnGiveAbility(FGameplayAbilitySpec& AbilitySpec) override;
	virtual void OnRemoveAbility(FGameplayAbilitySpec& AbilitySpec) override;
	
	static bool MatchesInputTag(const FGameplayAbilitySpec& Spec, const FGameplayTag& InputTag); 

private:
	/*** GAS 的 ClearAbility 是先回调 OnRemoveAbility、再 RemoveAtSwap 把 Spec 移出
	 *   ActivatableAbilities（这两个函数都不是 virtual，没有"移除完成"的钩子）。
	 *   在 OnRemoveAbility 里直接广播，监听者（技能栏 VM）读到的还是没删掉的旧列表 ——
	 *   收刀批量清除时，最后一次重建就会把最后一个能力永久留在界面上。
	 *   所以通知统一记账，本帧末再发。 ***/
	struct FPendingAbilityNotification
	{
		FGameplayAbilitySpec Spec;
		EAbilityChangeType Type;
	};

	void FlushPendingAbilityNotifications();
	void ScheduleAbilityNotificationFlush();

	TArray<FPendingAbilityNotification> PendingAbilityNotifications;

	bool bAbilityNotificationScheduled = false;
};
