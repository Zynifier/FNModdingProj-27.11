// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaLoadingScreenItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaLoadingScreenItemDefinition::UAthenaLoadingScreenItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaLoadingScreen;
}
