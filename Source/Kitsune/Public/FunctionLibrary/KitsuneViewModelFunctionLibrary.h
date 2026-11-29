#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "UI/ViewModel/ViewModelBase.h"
#include "UI/ViewModel/ViewModelWorldSubsystem.h"
#include "KitsuneViewModelFunctionLibrary.generated.h"

/**
 * 
 */
UENUM(BlueprintType)
enum class EViewModelAccessResult : uint8
{
	Valid UMETA(DisplayName = "Valid"),
	Invalid UMETA(DisplayName = "Invalid"),
};

/**
 * 
 */
UCLASS()
class KITSUNE_API UKitsuneViewModelFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * 
	 */
	UFUNCTION(BlueprintCallable, Category = "Kitsune | ViewModel",
		meta = (DeterminesOutputType = "ViewModelClass", ExpandEnumAsExecs = "ExecResult"))
	static UViewModelBase* FindViewModel(AActor* Owner, TSubclassOf<UViewModelBase> ViewModelClass,
	                                     EViewModelAccessResult& ExecResult);

	/**
	 * 
	 */
	template <class T>
	static T* GetViewModel(AActor* Owner, UObject* Context = nullptr, TFunction<void(T*)> Callback = nullptr)
	{
		if (!IsValid(Owner)) return nullptr;

		UViewModelWorldSubsystem* VMReg = UViewModelWorldSubsystem::Get(Owner);
		return VMReg ? VMReg->Get<T>(Owner, Context, MoveTemp(Callback)) : nullptr;
	}
};
