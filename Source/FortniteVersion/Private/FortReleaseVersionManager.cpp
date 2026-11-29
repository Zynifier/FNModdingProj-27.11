// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortReleaseVersionManager.h"
#include "AssetRegistry/AssetData.h"
#include "CoreGlobals.h"
#include "FortniteVersionModule.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogFortniteVersion, Display, All);

static const FName NAME_FortReleaseVersion(TEXT("FortReleaseVersion"));

const FFortReleaseVersion FFortReleaseVersionManager::InvalidVersion = FFortReleaseVersion(FName());
const FFortReleaseVersion FFortReleaseVersionManager::LegacyVersion = FFortReleaseVersion(FName(TEXT("Legacy")));
const FFortReleaseVersion FFortReleaseVersionManager::FutureVersion = FFortReleaseVersion(FName(TEXT("Future")));

FFortReleaseVersionManager::FFortReleaseVersionManager()
{
	GetCurrentVersion();
}

FFortReleaseVersionManager& FFortReleaseVersionManager::Get()
{
	static const FName ModuleName(TEXT("FortniteVersion"));
	return FModuleManager::GetModuleChecked<FFortniteVersionModule>(ModuleName).GetFortReleaseVersionManager();
}

const FFortReleaseVersion& FFortReleaseVersionManager::GetCurrentVersion()
{
	if (CurrentVersion == InvalidVersion)
	{
		FString ConfigPath = FString::Printf(TEXT("%sDefaultFortReleaseVersion.ini"), *FPaths::SourceConfigDir());
		FPaths::MakeStandardFilename(ConfigPath);

		FString CurrentVersionString;
		GConfig->GetString(TEXT("FortReleaseVersionManager"), TEXT("CurrentVersion"), CurrentVersionString, ConfigPath);
		CurrentVersionName = FName(*CurrentVersionString);

#if WITH_EDITOR && !UE_BUILD_SHIPPING
		DefaultVersion = FFortReleaseVersion(CurrentVersionName);

		FString OverrideVersionString;
		FFortReleaseVersion OverrideVersion;
		if (CanOverrideCurrentVersion()
			&& GConfig->GetString(TEXT("FortReleaseVersionManager"), TEXT("CurrentVersion"), OverrideVersionString, GEditorPerProjectIni)
			&& TryGetVersionFromString(OverrideVersionString, OverrideVersion))
		{
			UpdateCurrentVersion(OverrideVersion.VersionName);
			return CurrentVersion;
		}
#endif

		UpdateCurrentVersion(CurrentVersionName);
	}

	return CurrentVersion;
}

const FFortReleaseVersion& FFortReleaseVersionManager::GetDefaultVersion()
{
#if WITH_EDITOR && !UE_BUILD_SHIPPING
	GetCurrentVersion();
	return DefaultVersion;
#else
	return GetCurrentVersion();
#endif
}

const TArray<FFortReleaseVersion>& FFortReleaseVersionManager::GetAllVersions()
{
	if (AllVersions.Num() != 0)
	{
		return AllVersions;
	}

	FString ConfigPath = FString::Printf(TEXT("%sDefaultFortReleaseVersion.ini"), *FPaths::SourceConfigDir());
	FPaths::MakeStandardFilename(ConfigPath);

	TArray<FString> VersionStrings;
	GConfig->GetArray(TEXT("FortReleaseVersionManager"), TEXT("+AllVersions"), VersionStrings, ConfigPath);

	for (const FString& VersionString : VersionStrings)
	{
		AllVersionNames.Add(FName(*VersionString));
	}

	const int32 StartIndex = AllVersions.AddDefaulted(AllVersionNames.Num());
	for (int32 Index = 0; Index < AllVersionNames.Num(); ++Index)
	{
		AllVersions[StartIndex + Index] = FFortReleaseVersion(AllVersionNames[Index]);
	}

	AllVersions.InsertDefaulted(0, 2);
	AllVersions.AddDefaulted();

	AllVersions[0] = InvalidVersion;
	AllVersions[1] = LegacyVersion;
	AllVersions.Last() = FutureVersion;

	return AllVersions;
}

const FFortReleaseVersion& FFortReleaseVersionManager::GetFutureVersion() const
{
	return FutureVersion;
}

const FFortReleaseVersion& FFortReleaseVersionManager::GetLegacyVersion() const
{
	return LegacyVersion;
}

const FFortReleaseVersion& FFortReleaseVersionManager::GetInvalidVersion() const
{
	return InvalidVersion;
}

bool FFortReleaseVersionManager::TryGetVersionFromString(const FString& VersionString, FFortReleaseVersion& OutVersion)
{
	if (VersionString.IsEmpty())
	{
		return false;
	}

	const FFortReleaseVersion Version(FName(*VersionString));
	if (!GetAllVersions().Contains(Version))
	{
		return false;
	}

	OutVersion = Version;
	return true;
}

FFortReleaseVersion FFortReleaseVersionManager::GetVersionFromString(const FString& VersionString)
{
	FFortReleaseVersion Result;
	if (VersionString.IsEmpty())
	{
		return Result;
	}

	const FFortReleaseVersion Version(FName(*VersionString));
	const bool bHasVersion = GetAllVersions().Contains(Version);
	if (ensureMsgf(bHasVersion, TEXT("Version '%s' did not show up in the AllVersions list DefaultFortReleaseVersion.ini"), *VersionString))
	{
		Result = Version;
	}

	return Result;
}

FFortReleaseVersion FFortReleaseVersionManager::GetVersionFromAssetData(const FAssetData& AssetData)
{
	const FString VersionString = AssetData.GetTagValueRef<FString>(NAME_FortReleaseVersion);

	FFortReleaseVersion Result;
	if (!VersionString.IsEmpty())
	{
		const FFortReleaseVersion Version(FName(*VersionString));
		const bool bHasVersion = GetAllVersions().Contains(Version);
		if (ensureMsgf(bHasVersion, TEXT("Version '%s' did not show up in the AllVersions list DefaultFortReleaseVersion.ini while building from AssetData for asset %s."), *VersionString, *AssetData.GetObjectPathString()))
		{
			Result = Version;
		}
	}

	return Result;
}

bool FFortReleaseVersionManager::IsVersionGreaterThan(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB)
{
	int32 VerIdxA = INDEX_NONE;
	int32 VerIdxB = INDEX_NONE;
	GetVersionIndices(VersionA, VersionB, VerIdxA, VerIdxB);

	return VerIdxA > VerIdxB;
}

bool FFortReleaseVersionManager::IsVersionNewerThanCurrent(const FFortReleaseVersion& Version)
{
	return Version > GetCurrentVersion();
}

bool FFortReleaseVersionManager::IsVersionReleased(const FFortReleaseVersion& Version)
{
	if (ShouldIgnoreFortReleaseVersion())
	{
		return true;
	}

	return !IsVersionNewerThanCurrent(Version);
}

bool FFortReleaseVersionManager::CanOverrideCurrentVersion() const
{
#if WITH_EDITOR && !UE_BUILD_SHIPPING
	return true;
#else
	return false;
#endif
}

void FFortReleaseVersionManager::SetCurrentVersion(const FFortReleaseVersion& NewVersion)
{
#if WITH_EDITOR && !UE_BUILD_SHIPPING
	if (!CanOverrideCurrentVersion() || !GetAllVersions().Contains(NewVersion))
	{
		return;
	}

	if (NewVersion == GetDefaultVersion())
	{
		GConfig->RemoveKey(TEXT("FortReleaseVersionManager"), TEXT("CurrentVersion"), GEditorPerProjectIni);
	}
	else
	{
		GConfig->SetString(TEXT("FortReleaseVersionManager"), TEXT("CurrentVersion"), *NewVersion.ToString(), GEditorPerProjectIni);
	}
	GConfig->Flush(false, GEditorPerProjectIni);

	UpdateCurrentVersion(NewVersion.VersionName);
#endif
}

bool FFortReleaseVersionManager::ShouldIgnoreFortReleaseVersion()
{
	return FParse::Param(FCommandLine::Get(), TEXT("IgnoreFortReleaseVersion"));
}

void FFortReleaseVersionManager::UpdateCurrentVersion(FName NewVersionName)
{
	GetAllVersions();

	const FFortReleaseVersion NewVersion(NewVersionName);
	if (!(NewVersion == CurrentVersion))
	{
		const FFortReleaseVersion OldVersion = CurrentVersion;
		CurrentVersion = NewVersion;

		UE_LOG(LogFortniteVersion, Display, TEXT("FortReleaseVersion is now %s"), *CurrentVersion.ToString());

		FortReleaseVersionChangedDelegate.Broadcast(OldVersion, NewVersion);
	}
}

void FFortReleaseVersionManager::GetVersionIndices(const FFortReleaseVersion& VersionA, const FFortReleaseVersion& VersionB, int32& OutVerIdxA, int32& OutVerIdxB)
{
	const TArray<FFortReleaseVersion>& Versions = GetAllVersions();

	OutVerIdxA = INDEX_NONE;
	OutVerIdxB = INDEX_NONE;
	for (int32 Index = 0; Index < Versions.Num(); ++Index)
	{
		if (Versions[Index] == VersionA)
		{
			OutVerIdxA = Index;
			if (OutVerIdxB != INDEX_NONE)
			{
				break;
			}
		}

		if (Versions[Index] == VersionB)
		{
			OutVerIdxB = Index;
			if (OutVerIdxA != INDEX_NONE)
			{
				break;
			}
		}
	}

	ensureMsgf(OutVerIdxA != INDEX_NONE, TEXT("Invalid version %s not in AllVersions array in DefaultFortReleaseVersion.ini"), *VersionA.ToString());
	ensureMsgf(OutVerIdxB != INDEX_NONE, TEXT("Invalid version %s not in AllVersions array in DefaultFortReleaseVersion.ini"), *VersionB.ToString());
}
