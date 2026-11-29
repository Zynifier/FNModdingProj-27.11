// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaCallingCardItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaCallingCardItemDefinition::UAthenaCallingCardItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaCallingCard;
}
