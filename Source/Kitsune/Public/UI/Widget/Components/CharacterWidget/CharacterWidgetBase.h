#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FunctionLibrary/KitsuneViewModelFunctionLibrary.h"
#include "CharacterWidgetBase.generated.h"

class UASCViewModel;
class UViewModelBase;

/**
 * 
 */
UCLASS()
class KITSUNE_API UCharacterWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	void OnInitializeContext(AActor* OwnerActor);

	UFUNCTION(BlueprintImplementableEvent, meta = (DisplayName = OnInitializeContext))
	void BP_OnInitializeContext(UASCViewModel* VM);

	UFUNCTION(BlueprintPure)
	bool IsLocalPlayerPawn() const;

protected:
	UFUNCTION(BlueprintCallable, Category = "ViewModel",
		meta = (DeterminesOutputType = "Class", ExpandEnumAsExecs = "ExecResult"))
	UViewModelBase* GetOwningViewModelByClass(TSubclassOf<UViewModelBase> Class,
	                                          EViewModelAccessResult& ExecResult) const;

	void BindViewModel(UASCViewModel* VM);

	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "CharacterWidget")
	TWeakObjectPtr<AActor> CachedActor;

	UPROPERTY(BlueprintReadOnly, Category = "CharacterWidget")
	TWeakObjectPtr<UASCViewModel> BoundViewModel;
};
