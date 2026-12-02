// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CommonTypes/StructTypes.h"
#include "GameFramework/PlayerController.h"
#include "KitsunePlayerControllerBase.generated.h"

class UKitsuneInputConfig;
/**
 * 
 */
UCLASS()
class KITSUNE_API AKitsunePlayerControllerBase : public APlayerController
{
	GENERATED_BODY()
	
public:
	virtual void OnRep_Pawn() override;
	virtual void ClientReturnToMainMenuWithTextReason_Implementation(const FText& ReturnReason) override;
protected:
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void TravelToLevel(const FString& LevelName,
					   TSubclassOf<AGameModeBase> GameModeClass,
					   const bool bSeamless,
					   const bool bListen); 
	
	UFUNCTION(Server, Reliable)
	void Server_Authenticate(const FString& InAccessToken);
	
	virtual void OnControlledPawnChanged();
	virtual UKitsuneInputConfig* GetInputConfig() { return nullptr; }
	virtual bool ShouldApplyInputForPawn(const APawn* InPawn);
	
	/***   ...APlayerController Interface Begin...   ***/
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	/***   ...APlayerController Interface End...     ***/
	

};
