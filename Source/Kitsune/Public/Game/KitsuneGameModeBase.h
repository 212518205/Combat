// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Data/DataAssetFactionMatrix.h"
#include "GameFramework/GameModeBase.h"
#include "GameInstance/KitsuneTicket.h"
#include "KitsuneGameModeBase.generated.h"

/**
 * 
 */
UCLASS()
class KITSUNE_API AKitsuneGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	virtual APlayerController* Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal,
									 const FString& Options, const FUniqueNetIdRepl& UniqueId,
									 FString& ErrorMessage) override;
	
	virtual void PostLogin(APlayerController* NewPlayer) override;
	
protected:
	virtual void BeginPlay() override;
	
	
	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UDataAssetFactionMatrix> FactionPreset;
	
protected:
	TMap<TWeakObjectPtr<APlayerController>, FKitsuneTicketClaims> PendingClaims;
	
};
