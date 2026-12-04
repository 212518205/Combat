// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/KitsuneGameModeBase.h"

#include "Game/KitsuneGameStateBase.h"
#include "Game/KitsunePlayerState.h"
#include "Game/GameInstance/KitsuneTicket.h"
#include "Game/GameInstanceSubsystem/KitsuneInstanceSubsystem.h"

void AKitsuneGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	if (UKitsuneInstanceSubsystem* InstanceSubsystem = UKitsuneInstanceSubsystem::Get(this))
	{
		InstanceSubsystem->RegisterToControlPlane();
	}
	
	if (!HasAuthority() || FactionPreset.IsNull()) return;

	UDataAssetFactionMatrix* Matrix = FactionPreset.LoadSynchronous();
	if (!Matrix)
	{
		UE_LOG(LogTemp, Error, TEXT("[Kitsune] %s：阵营表加载失败 %s"), *GetName(), *FactionPreset.ToString());
		return;
	}

	if (AKitsuneGameStateBase* KitsuneGameState = GetGameState<AKitsuneGameStateBase>())
	{
		KitsuneGameState->SetFactionPreset(Matrix);
	}
}

APlayerController* AKitsuneGameModeBase::Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal,
	const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	const UWorld* World = GetWorld();
	const bool bTicketRequired =
		World && World->WorldType == EWorldType::Game && World->GetNetMode() == NM_DedicatedServer;

	if (!bTicketRequired)
	{
		return Super::Login(NewPlayer, InRemoteRole, Portal, Options, UniqueId, ErrorMessage);
	}
	
	const UKitsuneInstanceSubsystem* Inst = UKitsuneInstanceSubsystem::Get(this);
	if (!Inst || !Inst->IsReady())
	{
		ErrorMessage = TEXT("instance_not_ready");
		return nullptr;
	}
	
	FKitsuneTicketClaims Claims;
	if (!FKitsuneTicket::VerifyFromOptions(Options, Inst->GetSignKey(), Inst->GetInstanceID(), Claims, ErrorMessage))
	{
		return nullptr;
	}
	
	APlayerController* PC = Super::Login(NewPlayer, InRemoteRole, Portal, Options, UniqueId, ErrorMessage);
	if (PC && Claims.bValid)
	{
		PendingClaims.Add(PC, Claims);
	}
	
	return PC;
}

void AKitsuneGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (FKitsuneTicketClaims Claims; PendingClaims.RemoveAndCopyValue(NewPlayer, Claims))
	{
		if (AKitsunePlayerState* PS = NewPlayer->GetPlayerState<AKitsunePlayerState>())
		{
			PS->SetPlayerUID(Claims.AccountID);
		}
	}
}
