#include "UI/Widget/Components/Bars/KitsuneProgressBar.h"

#include "Components/ProgressBar.h"
#include "CommonNumericTextBlock.h"

void UKitsuneProgressBar::SetPercentTo(float InPercent, float InDuration)
{
	if (!ProgressBar_Base)
	{
		return;
	}

	TargetPercent = FMath::Clamp(InPercent, 0.f, 1.f);
	StartPercent = ProgressBar_Base->GetPercent();
	TweenDuration = InDuration;
	TweenElapsed = 0.f;

	if (TweenDuration <= 0.f || FMath::IsNearlyEqual(StartPercent, TargetPercent))
	{
		bTweening = false;
		ProgressBar_Base->SetPercent(TargetPercent);
		TextBlock_Base->SetCurrentValue(TargetPercent);
		return;
	}

	bTweening = true;
}

void UKitsuneProgressBar::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (!bTweening || !ProgressBar_Base)
	{
		return;
	}

	TweenElapsed += InDeltaTime;

	const float Alpha = FMath::Clamp(TweenElapsed / TweenDuration, 0.f, 1.f);

	if (Alpha >= 1.f)
	{
		bTweening = false;
		ProgressBar_Base->SetPercent(TargetPercent);
		TextBlock_Base->SetCurrentValue(TargetPercent);
		return;
	}

	ProgressBar_Base->SetPercent(FMath::Lerp(StartPercent, TargetPercent, FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f)));
	TextBlock_Base->SetCurrentValue(FMath::Lerp(StartPercent, TargetPercent, FMath::InterpEaseInOut(0.f, 1.f, Alpha, 2.f)));
}
