// Copyright Epic Games, Inc. All Rights Reserved.

#include "Version/FortReleaseVersionEditorLibrary.h"
#include "FortReleaseVersionManager.h"

bool UFortReleaseVersionEditorLibrary::EditorOnly_BuildFortReleaseVersionFromAssetData(const FAssetData& AssetData, FFortReleaseVersion& OutVersion)
{
	FFortReleaseVersionManager& ReleaseVersionManager = FFortReleaseVersionManager::Get();
	const FFortReleaseVersion Version = ReleaseVersionManager.GetVersionFromAssetData(AssetData);
	if (Version == ReleaseVersionManager.GetInvalidVersion())
	{
		return false;
	}

	OutVersion = Version;
	return true;
}

bool UFortReleaseVersionEditorLibrary::EditorOnly_BuildFortReleaseVersionFromString(const FString& VersionString, FFortReleaseVersion& OutVersion)
{
	return FFortReleaseVersionManager::Get().TryGetVersionFromString(VersionString, OutVersion);
}

bool UFortReleaseVersionEditorLibrary::EditorOnly_DoVersionSeasonsMatch(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB)
{
	return FFortReleaseVersion::DoVersionSeasonsMatch(VersionA, VersionB);
}

FFortReleaseVersion UFortReleaseVersionEditorLibrary::EditorOnly_GetCurrentFortReleaseVersion()
{
	return FFortReleaseVersionManager::Get().GetCurrentVersion();
}

FText UFortReleaseVersionEditorLibrary::EditorOnly_GetVersionDisplayTextForUIPurposes(const FFortReleaseVersion& Version)
{
	return Version.GetDisplayTextForUIPurposes();
}

int32 UFortReleaseVersionEditorLibrary::EditorOnly_GetVersionSeasonNumber(const FFortReleaseVersion& Version)
{
	return Version.GetSeasonNumber();
}

bool UFortReleaseVersionEditorLibrary::EditorOnly_IsVersionEqualTo(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB)
{
	return VersionA == VersionB;
}

bool UFortReleaseVersionEditorLibrary::EditorOnly_IsVersionGreaterThan(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB)
{
	return VersionA > VersionB;
}

bool UFortReleaseVersionEditorLibrary::EditorOnly_IsVersionLessThan(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB)
{
	return VersionA < VersionB;
}
