// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/FortEmoteItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UFortEmoteItemDefinition::UFortEmoteItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::Emote;
}

FText UFortEmoteItemDefinition::GetCommandName() const
{
	return FText();
}
