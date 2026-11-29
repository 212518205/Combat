#pragma once

#include "CoreMinimal.h"
#include "CommonListView.h"
#include "KitsuneCommonListView.generated.h"

class UListEntryMapping;
class UListEntryBase;
/**
 * 
 */
UCLASS(Abstract, Blueprintable, meta = (DisableNaiveTick))
class KITSUNE_API UKitsuneCommonListView : public UCommonListView
{
	GENERATED_BODY()

protected:
	virtual UUserWidget& OnGenerateEntryWidgetInternal(UObject* Item, TSubclassOf<UUserWidget> DesiredEntryClass, const TSharedRef<STableViewBase>& OwnerTable) override;
	virtual bool OnIsSelectableOrNavigableInternal(UObject* FirstSelectedItem) override;

private:
	TSubclassOf<UListEntryBase> ResolveEntryClass(UObject* Item) const;

	UPROPERTY(EditAnywhere, Category = "List Entry Settings")
	TObjectPtr<UListEntryMapping> ListEntryMapping;
};
