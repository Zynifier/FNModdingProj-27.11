// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FortReleaseVersion.generated.h"

USTRUCT(BlueprintType)
struct FORTNITEVERSION_API FFortReleaseVersion
{
	GENERATED_BODY()

	friend class FFortReleaseVersionManager;

public:
	FFortReleaseVersion();
	explicit FFortReleaseVersion(FName InVersionName);

	bool operator==(const FFortReleaseVersion& Other) const;
	bool operator!=(const FFortReleaseVersion& Other) const { return !(*this == Other); }
	bool operator<(const FFortReleaseVersion& Other) const;
	bool operator>(const FFortReleaseVersion& Other) const;
	bool operator<=(const FFortReleaseVersion& Other) const { return *this == Other || *this < Other; }
	bool operator>=(const FFortReleaseVersion& Other) const { return *this == Other || *this > Other; }

	FString ToString() const { return VersionName.ToString(); }
	FText GetDisplayTextForUIPurposes() const;
	int32 GetSeasonNumber() const;

	static bool DoVersionSeasonsMatch(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB);

private:
	UPROPERTY(EditAnywhere, Category="Version")
	FName VersionName;

};
