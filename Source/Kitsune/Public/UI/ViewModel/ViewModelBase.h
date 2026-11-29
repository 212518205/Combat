#pragma once

#include "CoreMinimal.h"
#include "ViewModelHostInfo.h"
#include "ViewModelBase.generated.h"

UENUM()
enum class EViewModelState :uint8
{
	None,
	Denied,
	Created,
	Binding,
	Ready,
	Destroyed,
};

/**
 *
 */
UCLASS(Abstract)
class KITSUNE_API UViewModelBase : public UObject
{
	GENERATED_BODY()

public:
	void InitializeContext(AActor* InOwner);
	void Deinitialize(); 

	void Refresh();

	virtual bool CanCreateFor(const FViewModelHostInfo& HostInfo) const;

	EViewModelState GetState() const { return State; }
	bool IsReady() const { return State == EViewModelState::Ready; }
	AActor* GetOwnerActor() const { return CachedOwner.Get(); }

protected:
	virtual UObject* ResolveSource() const { return nullptr; }

	virtual void OnBind(UObject* Source) {}

	virtual void OnSync(UObject* Source) {}

	virtual void OnSourceLost() {}

	void TryBindSource();

private:
	friend class UViewModelWorldSubsystem;

	TWeakObjectPtr<AActor> CachedOwner;
	EViewModelState State = EViewModelState::None;
};
