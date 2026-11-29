// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaConsumableEmoteItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaConsumableEmoteItemDefinition::UAthenaConsumableEmoteItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaConsumableEmote;
}
