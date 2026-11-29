#include "UI/ViewModel/ViewModelWorldSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UI/ViewModel/ViewModelBase.h"

namespace
{
	void ValidateViewModelClass(const UClass* ViewModelClass, const TCHAR* Caller)
	{
		checkf(IsValid(ViewModelClass), TEXT("VM %s 收到空 ViewModelClass"), Caller);

		if (ViewModelClass->HasAnyClassFlags(CLASS_Abstract))
		{
			UE_LOG(LogTemp, Fatal, TEXT("VM %s 收到的 %s 是 Abstract 类，无法创建实例"),
				Caller, *ViewModelClass->GetName());
		}
	}
}

UViewModelWorldSubsystem* UViewModelWorldSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine
		? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull)
		: nullptr;

	return World ? World->GetSubsystem<UViewModelWorldSubsystem>() : nullptr;
}

bool UViewModelWorldSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World != nullptr && World->GetNetMode() != NM_DedicatedServer;
}

void UViewModelWorldSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const UWorld* World = GetWorld();
	if (!IsValid(World)) return;

	ActorDestroyedHandle = World->AddOnActorDestroyedHandler(
		FOnActorDestroyed::FDelegate::CreateUObject(this, &ThisClass::HandleActorDestroyed));
}

void UViewModelWorldSubsystem::Deinitialize()
{
	if (const UWorld* World = GetWorld(); IsValid(World) && ActorDestroyedHandle.IsValid())
	{
		World->RemoveOnActorDestroyedHandler(ActorDestroyedHandle);
		ActorDestroyedHandle.Reset();
	}

	for (const TObjectPtr<UViewModelBase>& Entry : ViewModels)
	{
		UViewModelBase* ViewModel = Entry.Get();
		if (!IsValid(ViewModel)) continue;

		ViewModel->Deinitialize();
	}

	PendingReadyCallbacks.Reset(); 

	ViewModels.Empty();
	JudgeInstances.Empty();

	Super::Deinitialize();
}

UViewModelBase* UViewModelWorldSubsystem::GetByClass(AActor* Owner, const TSubclassOf<UViewModelBase> ViewModelClass,
                                                     UObject* Context, TFunction<void(UViewModelBase*)> Callback)
{
	ValidateViewModelClass(ViewModelClass, TEXT("GetByClass"));

	UViewModelBase* Judge = GetOrCreateJudge(ViewModelClass);
	if (!IsValid(Judge)) return nullptr;

	if (!IsValid(Owner))
	{
		UE_LOG(LogTemp, Error, TEXT("VM Get[%s] 的宿主 Actor 无效"), *ViewModelClass->GetName());
		return Judge;
	}

	UViewModelBase* ViewModel = FindByClass(Owner, ViewModelClass);
	if (!ViewModel)
	{
		if (!Judge->CanCreateFor(FViewModelHostInfo::Build(Owner)))
		{
			return Judge;
		}

		ViewModel = CreateByClass(Owner, ViewModelClass);
	}

	if (!IsValid(ViewModel)) return Judge;

	if (Callback)
	{
		if (IsValid(Context))
		{
			PendingReadyCallbacks.FindOrAdd(ViewModel).Add(Context, MoveTemp(Callback));
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("VM Get[%s] 传了 Callback 但 Context 无效，回调被丢弃"),
				*ViewModelClass->GetName());
		}
	}

	ViewModel->TryBindSource();

	if (ViewModel->IsReady())
	{
		FlushReadyCallbacks(ViewModel);
	}

	return ViewModel;
}

void UViewModelWorldSubsystem::FlushReadyCallbacks(UViewModelBase* ViewModel) 
{
	if (!IsValid(ViewModel)) return;

	TMap<TWeakObjectPtr<UObject>, TFunction<void(UViewModelBase*)>> Waiters;
	if (!PendingReadyCallbacks.RemoveAndCopyValue(ViewModel, Waiters)) return;

	for (auto& [Context, Callback] : Waiters)
	{
		if (!Context.IsValid() || !Callback) continue;

		Callback(ViewModel);
	}
}

void UViewModelWorldSubsystem::NotifyHostDataSourceReady(AActor* Host) 
{
	if (!IsValid(Host)) return;

	TArray<TWeakObjectPtr<UViewModelBase>> Targets;
	for (const TObjectPtr<UViewModelBase>& Entry : ViewModels)
	{
		UViewModelBase* ViewModel = Entry.Get();
		if (!IsValid(ViewModel) || ViewModel->IsReady()) continue;
		if (ViewModel->GetOwnerActor() != Host) continue;

		Targets.Add(ViewModel);
	}

	for (const TWeakObjectPtr<UViewModelBase>& Target : Targets)
	{
		UViewModelBase* ViewModel = Target.Get();
		if (!IsValid(ViewModel)) continue;

		ViewModel->TryBindSource(); 

		if (ViewModel->IsReady())
		{
			FlushReadyCallbacks(ViewModel);
		}
	}
}

UViewModelBase* UViewModelWorldSubsystem::CreateByClass(AActor* Owner, const TSubclassOf<UViewModelBase> ViewModelClass)
{
	ValidateViewModelClass(ViewModelClass, TEXT("CreateByClass"));
	if (!IsValid(Owner))
	{
		UE_LOG(LogTemp, Error, TEXT("VM %s 有无效的宿主，无法创建"), *ViewModelClass->GetName());
		return nullptr;
	}

	UViewModelBase* ViewModel = NewObject<UViewModelBase>(this, ViewModelClass);
	if (!IsValid(ViewModel)) return nullptr;

	ViewModel->InitializeContext(Owner);

	if (ViewModel->GetState() == EViewModelState::Denied)
	{
		UE_LOG(LogTemp, Warning, TEXT("VM %s 被 CanCreateFor 拒绝，未注册"), *ViewModelClass->GetName());
		return nullptr;
	}

	ViewModels.Add(ViewModel);

	return ViewModel;
}

UViewModelBase* UViewModelWorldSubsystem::FindByClass(AActor* Owner, const TSubclassOf<UViewModelBase> ViewModelClass) const
{
	if (!IsValid(Owner) || !IsValid(ViewModelClass)) return nullptr;

	for (const TObjectPtr<UViewModelBase>& Entry : ViewModels)
	{
		UViewModelBase* ViewModel = Entry.Get();
		if (!IsValid(ViewModel)) continue;
		if (ViewModel->GetOwnerActor() != Owner) continue;
		if (ViewModel->GetClass() != ViewModelClass) continue;

		return ViewModel;
	}
	return nullptr;
}

UViewModelBase* UViewModelWorldSubsystem::GetOrCreateJudge(UClass* ViewModelClass)
{
	ValidateViewModelClass(ViewModelClass, TEXT("GetOrCreateJudge"));

	if (const TObjectPtr<UViewModelBase>* Existing = JudgeInstances.Find(ViewModelClass))
	{
		if (UViewModelBase* Cached = *Existing; IsValid(Cached))
		{
			return Cached;
		}
		JudgeInstances.Remove(ViewModelClass);
	}

	UViewModelBase* Judge = NewObject<UViewModelBase>(this, ViewModelClass);
	if (!IsValid(Judge))
	{
		UE_LOG(LogTemp, Fatal, TEXT("VM GetOrCreateJudge NewObject 失败"));
		return nullptr;
	}

	Judge->InitializeContext(nullptr);
	JudgeInstances.Add(ViewModelClass, Judge);

	return Judge;
}

void UViewModelWorldSubsystem::Remove(AActor* Owner)
{
	if (!IsValid(Owner)) return;

	for (const TObjectPtr<UViewModelBase>& Entry : ViewModels)
	{
		UViewModelBase* ViewModel = Entry.Get();
		if (!IsValid(ViewModel)) continue;
		if (ViewModel->GetOwnerActor() != Owner) continue;

		ViewModel->Deinitialize();
		PendingReadyCallbacks.Remove(ViewModel);
	}

	ViewModels.RemoveAll([Owner](const TObjectPtr<UViewModelBase>& Entry)
	{
		const UViewModelBase* ViewModel = Entry.Get();
		if (!IsValid(ViewModel)) return true;
		return ViewModel->GetOwnerActor() == Owner;
	});
}

void UViewModelWorldSubsystem::HandleActorDestroyed(AActor* DestroyedActor)
{
	if (!IsValid(DestroyedActor)) return;

	Remove(DestroyedActor);
}
