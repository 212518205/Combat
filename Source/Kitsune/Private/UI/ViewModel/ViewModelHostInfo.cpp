#include "UI/ViewModel/ViewModelHostInfo.h"

#include "AbilitySystemInterface.h"
#include "GameFramework/Pawn.h"

FViewModelHostInfo FViewModelHostInfo::Build(const AActor* InHost)
{
	FViewModelHostInfo Info;
	Info.Host = InHost;
	if (!IsValid(InHost))return Info;
	
	Info.NetMode = InHost->GetNetMode();
	Info.bHasAuthority = InHost->HasAuthority();

	Info.bHasASC = Cast<IAbilitySystemInterface>(InHost) != nullptr;
	
	if (const APawn* Pawn = Cast<APawn>(InHost))
	{
		Info.bLocallyControlled = Pawn->IsLocallyControlled();
		Info.bPlayerControlled = Pawn->IsPlayerControlled() || Info.bLocallyControlled;
	}
	
	return Info;
}
