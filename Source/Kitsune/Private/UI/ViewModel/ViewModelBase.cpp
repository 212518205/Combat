#include "UI/ViewModel/ViewModelBase.h"

void UViewModelBase::InitializeContext(AActor* InOwner)
{
	if (!IsValid(InOwner))
	{
		CachedOwner.Reset();
		State = EViewModelState::Denied;
		return;
	}

	CachedOwner = InOwner;

	if (!CanCreateFor(FViewModelHostInfo::Build(InOwner)))
	{
		State = EViewModelState::Denied;
		return;
	}

	State = EViewModelState::Created;
}

void UViewModelBase::Refresh() 
{
	if (State != EViewModelState::Ready) return;

	if (UObject* Source = ResolveSource())
	{
		OnSync(Source);
	}
}

void UViewModelBase::Deinitialize()
{
	if (State == EViewModelState::Destroyed) return;

	OnSourceLost(); 

	CachedOwner.Reset();
	State = EViewModelState::Destroyed;
}

bool UViewModelBase::CanCreateFor(const FViewModelHostInfo& HostInfo) const
{
	UE_LOG(LogTemp, Error, TEXT("VM[%s] 未实现 CanCreateFor，默认拒绝创建"), *GetName());
	return false;
}

void UViewModelBase::TryBindSource() 
{
	if (State != EViewModelState::Created) return;

	UObject* Source = ResolveSource();
	if (!Source)
	{
		UE_LOG(LogTemp, Verbose, TEXT("VM %s 数据源未就绪，等待子系统驱动"), *GetName());
		return;
	}

	State = EViewModelState::Binding;
	OnBind(Source);
	OnSync(Source);

	State = EViewModelState::Ready;
}
