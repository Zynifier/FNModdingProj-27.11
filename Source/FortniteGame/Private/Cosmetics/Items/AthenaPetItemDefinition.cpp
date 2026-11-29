// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaPetItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaPetItemDefinition::UAthenaPetItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaPetCosmetic;
}

TSubclassOf<AFortPlayerPet> UAthenaPetItemDefinition::GetPetPrefabClass() const
{
	return TSubclassOf<AFortPlayerPet>();
}
