// Copyright Epic Games, Inc. All Rights Reserved.

#include "STW/GameDataSTW.h"
#include "FortAssetManager.h"
#include "GameData/FortTimeOfDayData.h"

UGameDataSTW* UGameDataSTW::Get()
{
	return UFortAssetManager::Get().GetGameDataSTW();
}

UFortTimeOfDayData* UGameDataSTW::GetFortTimeOfDayData()
{
	return FortGetSoftObject(FortTimeOfDayData, true, UFortAssetManager::ShouldKeepSoftObjectsAlive());
}

float UGameDataSTW::GetPersonalXpBoost()
{
	return UFortAssetManager::Get().GetGameDataSTW()->PersonalBoost_XpBonusPercent;
}

TSoftObjectPtr<UFortTeamPerkItemDefinition> UGameDataSTW::GetRecruitmentRewardForHero(UFortHeroType* Hero)
{
	return TSoftObjectPtr<UFortTeamPerkItemDefinition>();
}

float UGameDataSTW::GetTeamXpBoost()
{
	return UFortAssetManager::Get().GetGameDataSTW()->GroupBoost_XpBonusPercent;
}

int32 UGameDataSTW::GetXpPerAccountLevel()
{
	return UFortAssetManager::Get().GetGameDataSTW()->XpPerAccountLevel;
}
