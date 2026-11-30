
#include "Game/KitsunePlayerState.h"
#include"AbilitySystem/KitsuneAbilitySystemComponent.h"
#include"AbilitySystem/KitsuneAttributeSet.h"
#include "Net/UnrealNetwork.h"

AKitsunePlayerState::AKitsunePlayerState()
{
	AbilitySystemComponent = CreateDefaultSubobject<UKitsuneAbilitySystemComponent>(
		"AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Full);
	AttributeSet = CreateDefaultSubobject<UKitsuneAttributeSet>("AttributeSet");

	SetNetUpdateFrequency(100.f);
}

UAbilitySystemComponent* AKitsunePlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

UAttributeSet* AKitsunePlayerState::GetAttributeSet() const
{
	return AttributeSet;
}

void AKitsunePlayerState::SetPlayerUID(const int64 InUID)
{
	if (!HasAuthority())
	{
		UE_LOG(LogTemp, Warning, TEXT("Auth 非权威端设置UID = %lld"), InUID);
		return;
	}
	
	if (PlayerUID == InUID)return;
	
	PlayerUID = InUID;
	ForceNetUpdate();
	OnRep_PlayerUID();
}

void AKitsunePlayerState::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, PlayerUID);
}

void AKitsunePlayerState::OnRep_PlayerUID()
{
	UE_LOG(LogTemp, Verbose, TEXT("[PS] PlayerUID=%lld NetMode=%d"),
	   PlayerUID, static_cast<int32>(GetNetMode()));
	OnPlayerUIDChanged.Broadcast(PlayerUID);
}
