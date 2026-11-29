// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaMapMarkerItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaMapMarkerItemDefinition::UAthenaMapMarkerItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaMapMarker;
}
