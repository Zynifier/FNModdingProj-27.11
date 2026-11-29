// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaHatItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaHatItemDefinition::UAthenaHatItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaHat;
}
