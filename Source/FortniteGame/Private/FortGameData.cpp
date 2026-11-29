// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortGameData.h"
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
