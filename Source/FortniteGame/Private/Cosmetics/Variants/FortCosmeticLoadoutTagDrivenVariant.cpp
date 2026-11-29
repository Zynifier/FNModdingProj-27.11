// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/Variants/FortCosmeticLoadoutTagDrivenVariant.h"

FGameplayTag UFortLoadoutTagDrivenVariantScript::DetermineVariantSelection_Implementation(const FFortAthenaLoadout& Loadout) const
{
	return FGameplayTag();
}

bool FFortCosmeticDependentSwapData::AreRequirementsMet(const FFortAthenaLoadout& Loadout) const
{
	return false;
}
