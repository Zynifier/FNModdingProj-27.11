// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaVictoryPoseItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaVictoryPoseItemDefinition::UAthenaVictoryPoseItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaVictoryPose;
}
