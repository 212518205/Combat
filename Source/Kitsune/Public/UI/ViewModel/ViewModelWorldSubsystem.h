#pragma once

#include "CoreMinimal.h"
#include "ViewModelBase.h"
#include "Subsystems/WorldSubsystem.h"
#include "ViewModelWorldSubsystem.generated.h"

class UViewModelBase;

/**
 * 
 */
UCLASS()
class KITSUNE_API UViewModelWorldSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UViewModelWorldSubsystem* Get(const UObject* WorldContextObject);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UViewModelBase* GetByClass(AActor* Owner, TSubclassOf<UViewModelBase> ViewModelClass,
	                           UObject* Context = nullptr, TFunction<void(UViewModelBase*)> Callback = nullptr);

	template <class T>
	T* Get(AActor* Owner, UObject* Context = nullptr, TFunction<void(T*)> Callback = nullptr);

	template <class T>
	T* Find(AActor* InHost) const;

	UViewModelBase* FindByClass(AActor* Owner, TSubclassOf<UViewModelBase> ViewModelClass) const;

	void NotifyHostDataSourceReady(AActor* Host);

protected:
	UViewModelBase* CreateByClass(AActor* Owner, TSubclassOf<UViewModelBase> ViewModelClass);

	UViewModelBase* GetOrCreateJudge(UClass* ViewModelClass);

	void Remove(AActor* Owner);
	void HandleActorDestroyed(AActor* DestroyedActor);

	void FlushReadyCallbacks(UViewModelBase* ViewModel);

	TMap<TWeakObjectPtr<UViewModelBase>, TMap<TWeakObjectPtr<UObject>, TFunction<void(UViewModelBase*)>>>
		PendingReadyCallbacks;
	FDelegateHandle ActorDestroyedHandle;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UViewModelBase>> ViewModels;

	UPROPERTY(Transient)
	TMap<TObjectPtr<UClass>, TObjectPtr<UViewModelBase>> JudgeInstances;
};

template <class T>
T* UViewModelWorldSubsystem::Get(AActor* Owner, UObject* Context, TFunction<void(T*)> Callback)
{
	static_assert(TIsDerivedFrom<T, UViewModelBase>::Value,
		"UViewModelWorldSubsystem::Get<T> 的 T 必须是 UViewModelBase 的子类");

	TFunction<void(UViewModelBase*)> TypedCallback;
	if (Callback)
	{
		TypedCallback = [Inner = MoveTemp(Callback)](UViewModelBase* ViewModel)
		{
			if (T* Typed = Cast<T>(ViewModel))
			{
				Inner(Typed);
			}
		};
	}

	return static_cast<T*>(GetByClass(Owner, T::StaticClass(), Context, MoveTemp(TypedCallback)));
}

template <class T>
T* UViewModelWorldSubsystem::Find(AActor* InHost) const
{
	static_assert(TIsDerivedFrom<T, UViewModelBase>::Value,
		"UViewModelWorldSubsystem::Find<T> 的 T 必须是 UViewModelBase 的子类");

	return static_cast<T*>(FindByClass(InHost, T::StaticClass()));
}
