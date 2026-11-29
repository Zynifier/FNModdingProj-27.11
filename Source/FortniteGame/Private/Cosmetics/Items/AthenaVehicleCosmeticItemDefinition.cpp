// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaVehicleCosmeticItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaVehicleCosmeticItemDefinition::UAthenaVehicleCosmeticItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaVehicleCosmetic;
}
