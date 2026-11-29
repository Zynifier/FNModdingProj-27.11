// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaRewardEventGraphCosmeticItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaRewardEventGraphCosmeticItemDefinition::UAthenaRewardEventGraphCosmeticItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::RegCosmeticDef;
}
