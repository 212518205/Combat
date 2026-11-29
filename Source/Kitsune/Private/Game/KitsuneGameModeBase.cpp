// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/KitsuneGameModeBase.h"

#include "Game/KitsuneGameStateBase.h"

void AKitsuneGameModeBase::BeginPlay()
{
	Super::BeginPlay();
	
	// [KS-EDIT] 用 IsNull() 判断是否配置；IsValid() 是"已加载且有效"，资产未加载时会误判为未配置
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
