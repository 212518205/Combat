// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/GameInstance/KitsuneGameInstance.h"

#include "UIManagerSubsystem.h"
#include "Game/GameInstanceSubsystem/KitsuneSaveSubsystem.h"

FGameInstancePIEResult UKitsuneGameInstance::InitializeForPlayInEditor(int32 PIEInstanceIndex,
                                                                       const FGameInstancePIEParameters& Params)
{
	return Super::InitializeForPlayInEditor(PIEInstanceIndex, Params);
}

void UKitsuneGameInstance::OnWorldChanged(UWorld* OldWorld, UWorld* NewWorld)
{
	Super::OnWorldChanged(OldWorld, NewWorld);
	
	if (UUIManagerSubsystem* UIManager = GetSubsystem<UUIManagerSubsystem>())
	{
		UIManager->OnWorldChangedCleanup(NewWorld);
	}
}
