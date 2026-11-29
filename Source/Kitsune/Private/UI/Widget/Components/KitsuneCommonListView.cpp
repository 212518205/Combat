#include "UI/Widget/Components/KitsuneCommonListView.h"

#include "FunctionLibrary/KitsuneInventoryFunctionLibrary.h"
#include "Inventory/InventoryItemInstance.h"
#include "Inventory/InventoryItemTrait.h"
#include "Inventory/Trait/InventoryItemTrait_Interact.h"
#include "UI/DataObjects/ListDataObjectCollection.h"
#include "UI/Widget/Components/ListEntryMapping.h"
#include "UI/Widget/Option/ListEntries/ListEntryBase.h"

TSubclassOf<UListEntryBase> UKitsuneCommonListView::ResolveEntryClass(UObject* Item) const
{
	if (!Item || !ListEntryMapping) return {};

	if (const UInventoryItemInstance* ItemInstance = Cast<UInventoryItemInstance>(Item))
	{
		const UInventoryItemTrait_Interact* TraitInteract =
			UInventoryFunctionLibrary::FindItemDefinitionTrait<UInventoryItemTrait_Interact>(
				ItemInstance->GetItemDef());

		if (!TraitInteract)
		{
			UE_LOG(LogTemp, Warning, TEXT("[Kitsune] %s 未配置交互 Trait，回退默认 Entry"),
			       *ItemInstance->GetName());
			return {};
		}

		return ListEntryMapping->FindEntryClassByItemTrait(TraitInteract);
	}

	if (const UListDataObjectBase* ListDataObject = Cast<UListDataObjectBase>(Item))
	{
		return ListEntryMapping->FindEntryClassByDataObject(ListDataObject);
	}

	return {};
}

UUserWidget& UKitsuneCommonListView::OnGenerateEntryWidgetInternal(UObject* Item,
                                                                   TSubclassOf<UUserWidget> DesiredEntryClass, const TSharedRef<STableViewBase>& OwnerTable)
{
	if (IsDesignTime())
	{
		return Super::OnGenerateEntryWidgetInternal(Item, DesiredEntryClass, OwnerTable);
	}

	if (const TSubclassOf<UListEntryBase> FoundEntryClass = ResolveEntryClass(Item))
	{
		return GenerateTypedEntry<UListEntryBase>(FoundEntryClass, OwnerTable);
	}

	return Super::OnGenerateEntryWidgetInternal(Item, DesiredEntryClass, OwnerTable);
}

bool UKitsuneCommonListView::OnIsSelectableOrNavigableInternal(UObject* FirstSelectedItem)
{
	if (!FirstSelectedItem)return false;
	
	return !FirstSelectedItem->IsA<UListDataObjectCollection>();
}
