// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FortReleaseVersion.h"

struct FAssetData;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnFortReleaseVersionChanged, const FFortReleaseVersion&, const FFortReleaseVersion&);

class FORTNITEVERSION_API FFortReleaseVersionManager
{
	friend struct FFortReleaseVersion;

public:
	FFortReleaseVersionManager();

	static FFortReleaseVersionManager& Get();

	const FFortReleaseVersion& GetCurrentVersion();
	const FFortReleaseVersion& GetDefaultVersion();
	const TArray<FFortReleaseVersion>& GetAllVersions();

	const FFortReleaseVersion& GetFutureVersion() const;
	const FFortReleaseVersion& GetLegacyVersion() const;
	const FFortReleaseVersion& GetInvalidVersion() const;

	bool TryGetVersionFromString(const FString& VersionString, FFortReleaseVersion& OutVersion);
	FFortReleaseVersion GetVersionFromString(const FString& VersionString);
	FFortReleaseVersion GetVersionFromAssetData(const FAssetData& AssetData);

	bool IsVersionGreaterThan(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB);
	bool IsVersionNewerThanCurrent(const FFortReleaseVersion& Version);
	bool IsVersionReleased(const FFortReleaseVersion& Version);

	bool CanOverrideCurrentVersion() const;
	void SetCurrentVersion(const FFortReleaseVersion& NewVersion);

	static bool ShouldIgnoreFortReleaseVersion();

	FOnFortReleaseVersionChanged& OnFortReleaseVersionChanged() { return FortReleaseVersionChangedDelegate; }

private:
	void UpdateCurrentVersion(FName NewVersionName);
	void GetVersionIndices(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB, int32& OutVerIdxA, int32& OutVerIdxB);

	static const FFortReleaseVersion InvalidVersion;
	static const FFortReleaseVersion LegacyVersion;
	static const FFortReleaseVersion FutureVersion;

	FFortReleaseVersion CurrentVersion;
	FFortReleaseVersion DefaultVersion;
	TArray<FFortReleaseVersion> AllVersions;
	FOnFortReleaseVersionChanged FortReleaseVersionChangedDelegate;
	FName CurrentVersionName;
	TArray<FName> AllVersionNames;
};
