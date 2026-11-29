// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaDanceItemDefinition.h"
#include "Items/FortItemTypeEnum.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Cosmetics_EmoteType_Dance, "Cosmetics.EmoteType.Dance");

UAthenaDanceItemDefinition::UAthenaDanceItemDefinition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GroupEmotePositionOffsetTolerance = 15.0f;
	GroupEmoteFollowDistance = 120.0f;
	ItemType = EFortItemType::AthenaDance;
	GrantToProfileType = TEXT("athena");
	GameplayTags.AddTag(TAG_Cosmetics_EmoteType_Dance);
	WalkForwardSpeed = 300.0f;
	bHolsterWeapon = true;
	GroupEmotePositionOffset = FVector::ZeroVector;
	bUseMetaTagsFromPickaxeActor = true;
}

FText UAthenaDanceItemDefinition::GetChatTriggerCommandName() const
{
	return FText();
}

TSoftClassPtr<UFortGameplayAbility> UAthenaDanceItemDefinition::GetCustomDanceAbility() const
{
	return TSoftClassPtr<UFortGameplayAbility>();
}
