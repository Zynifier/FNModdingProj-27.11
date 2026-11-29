// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameData/FortTimeOfDayData.h"
#include "FortGlobals.h"
#include "FortSubGameTypes.h"
#include "STW/GameDataSTW.h"

UFortTimeOfDayData* UFortTimeOfDayData::Get()
{
	if (UFortGlobals::IsInSubGame(nullptr, ESubGame::Campaign))
	{
		return UGameDataSTW::Get()->GetFortTimeOfDayData();
	}

	return nullptr;
}

TSoftClassPtr<AInfo> UFortTimeOfDayData::GetTimeOfDayManagerForGameContext(const FGameplayTagContainer& GameContextTags)
{
	for (FWorldAmbientPropertiesMatchingGameContext& WorldAmbientProperties : WorldAmbientPropertiesList)
	{
		if (WorldAmbientProperties.QueryToMatch.Matches(GameContextTags))
		{
			return WorldAmbientProperties.TimeOfDayTheme.GetRandomTimeOfDayManager();
		}
	}

	return TSoftClassPtr<AInfo>();
}
