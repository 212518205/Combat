#include "UI/Widget/Components/CharacterWidget/CharacterWidgetBase.h"

#include "Characters/KitsuneCharacter.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "UI/ViewModel/ASCViewModel.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "UI/ViewModel/ViewModelWorldSubsystem.h"

void UCharacterWidgetBase::OnInitializeContext(AActor* OwnerActor)
{
	CachedActor = OwnerActor;

	if (IsLocalPlayerPawn())
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	
	UViewModelWorldSubsystem* VMReg = UViewModelWorldSubsystem::Get(this);
	AActor* OwningActor = CachedActor.Get();
	if (!VMReg || !IsValid(OwningActor)) return;

	VMReg->Get<UASCViewModel>(OwningActor, this,
		[this](UASCViewModel* ReadyVM)
		{
			BindViewModel(ReadyVM);
		});
}

void UCharacterWidgetBase::BindViewModel(UASCViewModel* VM)
{
	if (BoundViewModel.Get() == VM) return;

	if (UASCViewModel* OldVM = BoundViewModel.Get())
	{
		OldVM->OnHealthPercentChanged.RemoveAll(this);
	}

	BoundViewModel = nullptr;

	if (!IsValid(VM) || !VM->IsReady()) return;

	BoundViewModel = VM;

	if (const AKitsuneCharacter* KitsuneOwner = Cast<AKitsuneCharacter>(CachedActor.Get()))
	{
		const APlayerState* OwnerPlayerState = KitsuneOwner->GetPlayerState();
		UE_LOG(LogTemp, Warning, TEXT("[VMBIND] Actor=%s Player=%s Health=%.1f/%.1f"),
			*KitsuneOwner->GetName(),
			OwnerPlayerState ? *OwnerPlayerState->GetPlayerName() : TEXT("None"),
			VM->Health, VM->MaxHealth);
	}

	BP_OnInitializeContext(VM);
}

void UCharacterWidgetBase::NativeDestruct()
{
	if (UASCViewModel* VM = BoundViewModel.Get())
	{
		VM->OnHealthPercentChanged.RemoveAll(this);
	}
	BoundViewModel = nullptr;

	Super::NativeDestruct();
}

bool UCharacterWidgetBase::IsLocalPlayerPawn() const
{
	const AActor* OwningActor = CachedActor.Get();
	if (const APawn* OwningPawn = Cast<APawn>(OwningActor))
	{
		return OwningPawn->IsLocallyControlled() && OwningPawn->IsPlayerControlled();
	}

	return false;
}
UViewModelBase* UCharacterWidgetBase::GetOwningViewModelByClass(const TSubclassOf<UViewModelBase> Class,
                                                               EViewModelAccessResult& ExecResult) const
{
	return UKitsuneViewModelFunctionLibrary::FindViewModel(CachedActor.Get(), Class, ExecResult);
}
