// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaBackpackItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaBackpackItemDefinition::UAthenaBackpackItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaBackpack;
}
