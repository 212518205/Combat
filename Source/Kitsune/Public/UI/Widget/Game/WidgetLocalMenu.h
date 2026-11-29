#pragma once

#include "CoreMinimal.h"
#include "UI/Widget/WidgetActivatableBase.h"
#include "WidgetLocalMenu.generated.h"

class UMenuEntryMapping;
class UWrapBox;
class UASCViewModel;
class UMenuEntryData;
class UKitsuneCommonTileView;
/**
 * 
 */
UCLASS()
class KITSUNE_API UWidgetLocalMenu : public UWidgetActivatableBase
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	void LoadAllMenuTileData();
	void RefreshMenu();

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UDataTable> MenuDataTable;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UWrapBox> WrapBox_Menu;

	UPROPERTY(BlueprintReadOnly)
	TArray<UMenuEntryData*> CachedMenuTileData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	UMenuEntryMapping* TileEntryMapping;
};
