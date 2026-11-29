// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaItemWrapDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaItemWrapDefinition::UAthenaItemWrapDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaItemWrap;
}
