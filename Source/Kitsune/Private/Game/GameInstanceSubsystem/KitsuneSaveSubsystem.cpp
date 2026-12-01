#include "Game/GameInstanceSubsystem/KitsuneSaveSubsystem.h"

#include "Game/SaveGame/KitsuneSaveGame.h"
#include "Interfaces/SavableInterface.h"

void UKitsuneSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	CurrentSaveGame = UGlobalSaveGame::LoadOrCreate();
}

void UKitsuneSaveSubsystem::Deinitialize()
{
	FlushDirtySaves();
	
	Super::Deinitialize();
}

UKitsuneSaveSubsystem* UKitsuneSaveSubsystem::GetSaveSubsystem(const UObject* WorldContextObject)
{
	if (GEngine)
	{
		const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
		return UGameInstance::GetSubsystem<UKitsuneSaveSubsystem>(World->GetGameInstance());
	}
	return nullptr;
}

void UKitsuneSaveSubsystem::EnsureLoadedForPlayer(const int64 PlayerUID)
{
	FSaveGameContext* Found = PlayerSaveGameContexts.Find(PlayerUID);
	if (!Found || !Found->SaveGame)return;
	
	for (const TScriptInterface<ISavableInterface>& Target : Found->Targets)
	{
		UObject* Obj = Target.GetObject();
		if (!Obj || Found->LoadedTargets.Contains(Obj))continue;
		
		Target->LoadFrom(Found->SaveGame);
		Found->LoadedTargets.Add(Obj);
		UE_LOG(LogTemp, Warning, TEXT("[Load] uid=%lld target=%s"), PlayerUID, *Obj->GetName());
	}
}

void UKitsuneSaveSubsystem::RegisterForSaving(const int64 PlayerUID, const TScriptInterface<ISavableInterface>& Savable)
{
	if (PlayerUID <= 0 || !Savable) return;
	
	auto& [Targets, LoadedTargets, SaveGame] = PlayerSaveGameContexts.FindOrAdd(PlayerUID);
	if (!SaveGame)
	{
		SaveGame = UKitsuneSaveGame::LoadOrCreate(UKitsuneSaveGame::MakePlayerSlotName(PlayerUID));
	}
	if (!Targets.Contains(Savable))
	{
		Targets.Add(Savable);
	}
}

void UKitsuneSaveSubsystem::UnRegisterForSaving(const TScriptInterface<ISavableInterface>& Savable)
{
	if (!Savable) return;
	UObject* Obj = Savable.GetObject();
	if (!Obj) return;

	for (auto& [UID, Ctx] : PlayerSaveGameContexts)
	{
		if (Ctx.Targets.Remove(Savable) == 0) continue;

		Ctx.LoadedTargets.Remove(Obj);

		if (Ctx.SaveGame)
		{
			Savable->SaveTo(Ctx.SaveGame);
			Ctx.SaveGame->SaveToSlot(UKitsuneSaveGame::MakePlayerSlotName(UID));
		}
		break;
	}
}

void UKitsuneSaveSubsystem::SaveGameForPlayer(const int64 PlayerUID)
{
	if (FSaveGameContext* Found = PlayerSaveGameContexts.Find(PlayerUID))
	{
		for (const TScriptInterface<ISavableInterface>& Target : Found->Targets)
		{
			if (Target)
			{
				Target->SaveTo(Found->SaveGame);
			}
		}
		Found->SaveGame->SaveToSlot(UKitsuneSaveGame::MakePlayerSlotName(PlayerUID));
	}
}

void UKitsuneSaveSubsystem::LoadGameForPlayer(const int64 PlayerUID)
{
	FSaveGameContext* Found = PlayerSaveGameContexts.Find(PlayerUID);
	if (!Found)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Load] uid=%lld 没有存档上下文（还没有 Savable 注册过）"), PlayerUID);
		return;
	}

	const int32 SavedItems = Found->SaveGame ? Found->SaveGame->Inventory.Items.Num() : 0;
	UE_LOG(LogTemp, Warning, TEXT("[Load] uid=%lld targets=%d save=%d savedItems=%d"),
		PlayerUID, Found->Targets.Num(), Found->SaveGame ? 1 : 0, SavedItems);

	for (const TScriptInterface<ISavableInterface>& Target : Found->Targets)
	{
		const UObject* TargetObject = Target.GetObject();
		if (!TargetObject)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Load] uid=%lld 有目标已失效，跳过"), PlayerUID);
			continue;
		}

		Target->LoadFrom(Found->SaveGame);
		UE_LOG(LogTemp, Warning, TEXT("[Load] uid=%lld target=%s"), PlayerUID, *TargetObject->GetName());
	}
}

void UKitsuneSaveSubsystem::MarkDirty(const int64 PlayerUID)
{
	if (PlayerUID <= 0)return;
	DirtyUIDs.Add(PlayerUID);
	
	if (const UWorld* World = GetGameInstance()->GetWorld())
	{
		if (!World->GetTimerManager().IsTimerActive(SaveTimerHandle))
		{
			World->GetTimerManager().SetTimer(SaveTimerHandle, this, &ThisClass::FlushDirtySaves, SaveIntervalSeconds, false);
		}
	}
}

UKitsuneSaveGame* UKitsuneSaveSubsystem::GetOrCreatePlayerSaveGame(const int64 PlayerUID)
{
	if (FSaveGameContext* Found = PlayerSaveGameContexts.Find(PlayerUID))
	{
		if (Found->SaveGame)
		{
			return Found->SaveGame;
		}
	}
	auto& [Targets, LoadedTargets, SaveGame] = PlayerSaveGameContexts.FindOrAdd(PlayerUID);
	if (!SaveGame)
	{
		SaveGame = UKitsuneSaveGame::LoadOrCreate(UKitsuneSaveGame::MakePlayerSlotName(PlayerUID));
	}
	return SaveGame;
}

void UKitsuneSaveSubsystem::FlushDirtySaves()
{
	TSet<int64> Pending = MoveTemp(DirtyUIDs);
	DirtyUIDs.Reset();
	
	for (const int64 PlayerUID : Pending)
	{
		SaveGameForPlayer(PlayerUID);
	}
	
}













