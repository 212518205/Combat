#include "FunctionLibrary/KitsuneViewModelFunctionLibrary.h"

#include "UI/ViewModel/ViewModelBase.h"
#include "UI/ViewModel/ViewModelWorldSubsystem.h"

UViewModelBase* UKitsuneViewModelFunctionLibrary::FindViewModel(AActor* Owner,
                                                               const TSubclassOf<UViewModelBase> ViewModelClass,
                                                               EViewModelAccessResult& ExecResult)
{
	ExecResult = EViewModelAccessResult::Invalid;

	if (!IsValid(Owner) || !ViewModelClass) return nullptr;

	const UViewModelWorldSubsystem* VMReg = UViewModelWorldSubsystem::Get(Owner);
	if (!VMReg) return nullptr;

	UViewModelBase* ViewModel = VMReg->FindByClass(Owner, ViewModelClass);
	if (!IsValid(ViewModel) || !ViewModel->IsReady())
	{
		ExecResult = EViewModelAccessResult::Invalid;
		return nullptr;
	}

	ExecResult = EViewModelAccessResult::Valid;
	return ViewModel;
}
