#include "UI/Widget/Components/MainHud/WidgetAbilityEntry.h"

#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "UI/ViewModel/ASCViewModel.h"

void UWidgetAbilityEntry::AbilityEntryInitialize_Implementation(const FAbilityUIData& Data)
{
	if (!Data.IsValid()) return;

	if (Image_Ability)
	{
		Image_Ability->SetBrushFromTexture(Data.Icon);
	}

	if (Image_TriggerKey)
	{
		Image_TriggerKey->SetBrushFromTexture(Data.AbilityTriggerKeyIcon);
	}

	SetVisibility(ESlateVisibility::Visible);
}

void UWidgetAbilityEntry::ClearAbilityEntry_Implementation()
{
	ForceCollapse();
}

void UWidgetAbilityEntry::ForceCollapse()
{
	if (Image_Ability)
	{
		Image_Ability->SetBrushFromTexture(nullptr);
	}

	if (Image_TriggerKey)
	{
		Image_TriggerKey->SetBrushFromTexture(nullptr);
	}

	ClearCooldownContext();

	SetVisibility(ESlateVisibility::Collapsed);
}

void UWidgetAbilityEntry::ApplyCooldownContext(UASCViewModel* InViewModel, const FGameplayTag& InCooldownTag)
{
	if (CooldownViewModel.Get() != InViewModel || CachedCooldownTag != InCooldownTag)
	{
		bWasCoolingDown = false;
		RefreshCooldownVisual(false, 0.f, 0.f);
	}

	CooldownViewModel = InViewModel;
	CachedCooldownTag = InCooldownTag;
}

void UWidgetAbilityEntry::ClearCooldownContext()
{
	CooldownViewModel = nullptr;
	CachedCooldownTag = FGameplayTag();
	bWasCoolingDown = false;

	RefreshCooldownVisual(false, 0.f, 0.f);
}

void UWidgetAbilityEntry::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const UASCViewModel* VM = CooldownViewModel.Get();
	if (!VM || !CachedCooldownTag.IsValid())
	{
		return;
	}

	float RemainingTime = 0.f;
	float Duration = 0.f;

	if (!VM->GetCooldownInfo(CachedCooldownTag, RemainingTime, Duration) || Duration <= 0.f)
	{
		if (bWasCoolingDown)
		{
			bWasCoolingDown = false;
			RefreshCooldownVisual(false, 0.f, 0.f);
		}
		return;
	}

	bWasCoolingDown = true;
	RefreshCooldownVisual(true, FMath::Clamp(RemainingTime / Duration, 0.f, 1.f), RemainingTime);
}

void UWidgetAbilityEntry::RefreshCooldownVisual(bool bShow, float Percent, float RemainingTime)
{
	if (Progress_AbilityCooldown)
	{
		Progress_AbilityCooldown->SetPercent(bShow ? Percent : 0.f);
	}

	if (Text_AbilityCooldown)
	{
		Text_AbilityCooldown->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

		if (bShow)
		{
			FNumberFormattingOptions Options;
			Options.UseGrouping = false;
			Options.MinimumFractionalDigits = 2;
			Options.MaximumFractionalDigits = 2;

			Text_AbilityCooldown->SetText(FText::AsNumber(RemainingTime, &Options));
		}
	}
}
