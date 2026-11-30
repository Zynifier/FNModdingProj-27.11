// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortGameData.h"
#include "Announcement/FortClientAnnouncement.h"
#include "FortAssetManager.h"
#include "Materials/MaterialParameterCollection.h"

TArray<FName> UFortGameData::GetHighlightParamProfileNames()
{
	TArray<FName> Result;

	UFortGameData* GameData = UFortAssetManager::Get().GetGameData();
	for (const FFortHighlightParamProfile& Profile : GameData->HighlightParamProfiles)
	{
		if (!Profile.UniqueProfileName.IsNone())
		{
			Result.Add(Profile.UniqueProfileName);
		}
	}

	return Result;
}

TArray<FName> UFortGameData::GetHighlightStencilParamNames()
{
	TArray<FName> Result;

	UFortGameData* GameData = UFortAssetManager::Get().GetGameData();
	if (!GameData->StencilDefinitionCollection.IsNull())
	{
		UMaterialParameterCollection* Collection = FortGetSoftObject(GameData->StencilDefinitionCollection, true, UFortAssetManager::ShouldKeepSoftObjectsAlive());
		if (Collection)
		{
			Collection->GetParameterNames(Result, false);
		}
	}

	return Result;
}

float UFortGameData::GetQueuedAnnouncementPauseTime(EFortAnnouncementChannel Channel) const
{
	if (static_cast<uint8>(Channel) >= 3)
	{
		return 0.000000f;
	}
	return QueuedAnnouncementPauseTimes[static_cast<uint8>(Channel)];
}
