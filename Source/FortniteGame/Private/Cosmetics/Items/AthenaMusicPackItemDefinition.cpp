// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaMusicPackItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaMusicPackItemDefinition::UAthenaMusicPackItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ItemType = EFortItemType::AthenaMusicPack;
}

TSoftObjectPtr<UTexture2D> UAthenaMusicPackItemDefinition::GetCoverArt() const
{
	return TSoftObjectPtr<UTexture2D>();
}
