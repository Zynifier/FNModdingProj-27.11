// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaSkyDiveContrailItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaSkyDiveContrailItemDefinition::UAthenaSkyDiveContrailItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaSkyDiveContrail;
}

UFXSystemAsset* UAthenaSkyDiveContrailItemDefinition::GetContrailEffect(bool bInFrontend) const
{
	return nullptr;
}

TSoftObjectPtr<UFXSystemAsset> UAthenaSkyDiveContrailItemDefinition::GetContrailSoftPath(bool bInFrontend) const
{
	return TSoftObjectPtr<UFXSystemAsset>();
}
