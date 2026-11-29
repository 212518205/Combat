// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/UI/KitsuneWidgetComponent.h"

#include "UI/Widget/Components/CharacterWidget/CharacterWidgetBase.h"


void UKitsuneWidgetComponent::InitWidget()
{
	Super::InitWidget();
	
	if (UCharacterWidgetBase* CharacterWidget = Cast<UCharacterWidgetBase>(GetUserWidgetObject()))
	{
		CharacterWidget->OnInitializeContext(GetOwner());
	}
	
}
