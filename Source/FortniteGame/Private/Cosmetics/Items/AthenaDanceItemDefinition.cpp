// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaDanceItemDefinition.h"
#include "Items/FortItemTypeEnum.h"

UAthenaDanceItemDefinition::UAthenaDanceItemDefinition()
{
	// Emotes are AthenaDance items. Both of these otherwise default to 0 (WorldItem), so an emote that
	// doesn't store them itself gets a WorldItem primary asset ID and the AthenaDance scan skips it.
	// Max_None means "no override": GetPrimaryAssetId then uses ItemType.
	ItemType = EFortItemType::AthenaDance;
	PrimaryAssetIdItemTypeOverride = EFortItemType::Max_None;
}

FText UAthenaDanceItemDefinition::GetChatTriggerCommandName() const
{
	return FText();
}

TSoftClassPtr<UFortGameplayAbility> UAthenaDanceItemDefinition::GetCustomDanceAbility() const
{
	return TSoftClassPtr<UFortGameplayAbility>();
}
