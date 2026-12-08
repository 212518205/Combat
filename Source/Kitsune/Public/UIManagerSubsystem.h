#pragma once

#include "CoreMinimal.h"
#include "CommonTypes/EnumTypes.h"
#include "Input/KitsuneInputConfig.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UI/Widget/Components/KitsuneCommonButtonBase.h"
#include "UIManagerSubsystem.generated.h"

class UWidgetActivatableBase;
class UWidgetPrimaryLayout;
struct FGameplayTag;

enum class EAsyncPushWidgetState : uint8
{
	OnCreatedBeforePush,
	AfterPush,
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnButtonDescriptionUpdate, UKitsuneCommonButtonBase*, InButton, FText, InDescription);

/**
 * 
 */
UCLASS()
class KITSUNE_API UUIManagerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	static UUIManagerSubsystem* GetUIManager(const UObject* WorldContextObject);
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;

	void OnWorldChangedCleanup(const UWorld* NewWorld) const;

	UWidgetPrimaryLayout* GetRegisteredPrimaryLayout() const { return RegisteredPrimaryLayout; }

	void PushSoftWidgetToStackAsync(const FGameplayTag& InWidgetStackTag,
	                                const FGameplayTag InWidgetTag,
	                                TFunction<void(EAsyncPushWidgetState, UWidgetActivatableBase*)> AsyncPushCallback)const;

	void PushConfirmScreenToModalStackAsync(
		const EConfirmScreenType InScreenType, const FText& InScreenTitle, const FText& InScreenMsg, 
		TFunction<void(EConfirmScreenButtonResult)> ButtonClickedCallback) const ;

	/** UI 热键入口：只在 MainHUD 上生效，直接把目标界面 Push 到指定栈；已有界面或有弹窗时忽略 */
	void OnUIInputComplete(const FGameplayTag& StackTag, const FGameplayTag& WidgetTag);

	static void ExistedSetInputMode(APlayerController* InPC, ECommonInputMode InMode, EMouseCaptureMode InCaptureMode,
	                                bool bHideCursor);

	UFUNCTION(BlueprintCallable)
	void RegisterPrimaryLayoutWidget(UWidgetPrimaryLayout* InPrimaryLayout);

	UPROPERTY(BlueprintAssignable)
	FOnButtonDescriptionUpdate ButtonDescriptionUpdateDelegate;

protected:
	UPROPERTY(BlueprintReadOnly)
	UWidgetPrimaryLayout* RegisteredPrimaryLayout = nullptr;

private:
	/** 已经发起异步加载、但还没真正进栈的栈，防止连按热键重复打开 */
	TSet<FGameplayTag> PendingPushStacks;
};
