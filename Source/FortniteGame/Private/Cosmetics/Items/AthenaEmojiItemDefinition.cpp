// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Items/AthenaEmojiItemDefinition.h"

void UAthenaEmojiItemDefinition::ConfigureParticleSystem(UParticleSystemComponent* ParticleSystem, TSoftObjectPtr<UTexture2D> OverrideImage) const
{
}

FGameplayTag UAthenaEmojiItemDefinition::GetEmojiGameplayCueTag() const
{
	return EmojiGameplayCueTag;
}
