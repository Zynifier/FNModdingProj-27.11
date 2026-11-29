// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaPickaxeItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaPickaxeItemDefinition::UAthenaPickaxeItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaPickaxe;
}
