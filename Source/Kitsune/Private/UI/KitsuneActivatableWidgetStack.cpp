// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/KitsuneActivatableWidgetStack.h"

#include "UI/Widget/WidgetActivatableBase.h"


void UKitsuneActivatableWidgetStack::PopWidget()
{
	if (UCommonActivatableWidget* ActiveWidget = GetActiveWidget())
	{
		RemoveWidget(*ActiveWidget);
	}
}

void UKitsuneActivatableWidgetStack::ClearStack()
{
	if (!MySwitcher)
	{
		WidgetList.Reset();
		DisplayedWidget = nullptr;
		return;
	}

	SetSwitcherIndex(0, /*bInstantTransition=*/true);

	int32 Guard = 0;
	while (GetNumWidgets() > 0 && Guard++ < 64)
	{
		UCommonActivatableWidget* First = GetWidgetList()[0];
		if (!First)
		{
			break;
		}

		const int32 Before = GetNumWidgets();
		RemoveWidget(*First);
		if (GetNumWidgets() >= Before)
		{
			break;  
		}
	}

	WidgetList.Reset();
	DisplayedWidget = nullptr;
}

void UKitsuneActivatableWidgetStack::OnWidgetAddedToList(UCommonActivatableWidget& AddedWidget)
{
	if (MySwitcher)
	{
		MySwitcher->AddSlot() [AddedWidget.TakeWidget()];

		SetSwitcherIndex(MySwitcher->GetNumWidgets() - 1);
	}
}
