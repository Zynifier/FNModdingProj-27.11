// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortReleaseVersion.h"
#include "FortReleaseVersionManager.h"

FFortReleaseVersion::FFortReleaseVersion()
{
	VersionName = FFortReleaseVersionManager::InvalidVersion.VersionName;
}

FFortReleaseVersion::FFortReleaseVersion(FName InVersionName)
{
	VersionName = InVersionName;
}

bool FFortReleaseVersion::operator==(const FFortReleaseVersion& Other) const
{
	return VersionName == Other.VersionName;
}

bool FFortReleaseVersion::operator<(const FFortReleaseVersion& Other) const
{
	return FFortReleaseVersionManager::Get().IsVersionGreaterThan(Other, *this);
}

bool FFortReleaseVersion::operator>(const FFortReleaseVersion& Other) const
{
	return FFortReleaseVersionManager::Get().IsVersionGreaterThan(*this, Other);
}

FText FFortReleaseVersion::GetDisplayTextForUIPurposes() const
{
	return FText::FromName(VersionName);
}

int32 FFortReleaseVersion::GetSeasonNumber() const
{
	FString SeasonString;
	if (ToString().Split(TEXT("."), &SeasonString, nullptr))
	{
		return FCString::Atoi(*SeasonString);
	}

	return 0;
}

bool FFortReleaseVersion::DoVersionSeasonsMatch(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB)
{
	FString SeasonA;
	if (!VersionA.ToString().Split(TEXT("."), &SeasonA, nullptr))
	{
		return false;
	}

	FString SeasonB;
	if (!VersionB.ToString().Split(TEXT("."), &SeasonB, nullptr))
	{
		return false;
	}

	return SeasonA == SeasonB;
}
