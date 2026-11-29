// Copyright Epic Games, Inc. All Rights Reserved.

#include "LevelOverlay/FortLevelOverlayConfig.h"
#include "FortAssetManager.h"
#include "Engine/World.h"
#if WITH_EDITOR
#include "AssetRegistry/IAssetRegistry.h"
#endif

void UFortLevelOverlayConfig::GetOverlayList(TArray<FFortSourceWorldAndOverlayWorld>& OutOverlayList) const
{
	OutOverlayList.Append(OverlayList);
#if WITH_EDITORONLY_DATA
	if (GIsEditor)
	{
		OutOverlayList.Append(EditorOnlyOverlayList);
	}
#endif
}

#if WITH_EDITOR
bool UFortLevelOverlayConfig::RemoveOverlaysForUncookedMaps(TArray<FString>& OutRemovedOverlays, FString& OutFailureReason)
{
	if (!GIsEditor)
	{
		OutFailureReason = TEXT("You may only RemoveOverlaysForUncookedMaps in the editor");
		return false;
	}

	if (IAssetRegistry::GetChecked().IsLoadingAssets())
	{
		OutFailureReason = TEXT("The asset registry is still discovering assets. Try again once it is complete.");
		return false;
	}

	UFortAssetManager& AssetManager = UFortAssetManager::Get();
	AssetManager.UpdateManagementDatabase(false);

	for (int32 OverlayIndex = OverlayList.Num() - 1; OverlayIndex >= 0; --OverlayIndex)
	{
		const FFortSourceWorldAndOverlayWorld& Overlay = OverlayList[OverlayIndex];
		if (Overlay.bSpecifySourceWorld)
		{
			const FSoftObjectPath SourceWorldPath = Overlay.SourceWorld.ToSoftObjectPath();
			if (!SourceWorldPath.GetLongPackageFName().IsNone())
			{
				const EPrimaryAssetCookRule CookRule = AssetManager.GetPackageCookRule(FName(*SourceWorldPath.GetLongPackageName()));
				if (CookRule < EPrimaryAssetCookRule::ProductionCook)
				{
					OutRemovedOverlays.Add(Overlay.OverlayWorld.ToString());
					OverlayList.RemoveAt(OverlayIndex);
				}
			}
		}
	}

	if (OutRemovedOverlays.Num() > 0)
	{
		MarkPackageDirty();
	}

	return true;
}
#endif
