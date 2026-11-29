// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/AssetManager.h"
#include "GameplayTagContainer.h"
#include "Misc/DateTime.h"
#include "FortSubGameTypes.h"
#include "UObject/NoExportTypes.h"
#include "UObject/SoftObjectPtr.h"
#include "FortAssetManager.generated.h"

class IFortAccountItemDefinitionOverrideManagerInterface;
class UFortGameData;
class UGameDataBR;
class UGameDataCosmeticGating;
class UGameDataCosmetics;
class UGameDataSTW;
class UObject;

USTRUCT()
struct FFortGameFeatureInstallBundleURLData
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FString GameFeatureName;

	UPROPERTY()
	FString RequiredGameFeaturePluginName;

	UPROPERTY()
	TArray<FString> RequiredBundleNames;

	UPROPERTY()
	bool bShouldUninstallRequiredOnTerminate;

	UPROPERTY()
	FString OptionalGameFeaturePluginName;

	UPROPERTY()
	TArray<FString> OptionalBundleNames;

	UPROPERTY()
	bool bShouldUninstallOptionalOnTerminate;

	UPROPERTY()
	FString BasePluginDirectory;

	UPROPERTY()
	bool bAlwaysAllowDownloadOnCellular;

	UPROPERTY(Transient)
	bool bUserPaused;

};

USTRUCT()
struct FWorldHLODStreamingData
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TSet<FName> MediumLevelHLODPackageNames;

	UPROPERTY()
	TSet<FName> SplineHLODPackageNames;

	UPROPERTY()
	TArray<FName> MapsToRebuildHLODs;

};

UCLASS(Config=Game, MinimalAPI)
class UFortAssetManager : public UAssetManager
{
	GENERATED_BODY()

	friend class UFortAnimNotifyState_SpawnPickaxe;

public:
	FORTNITEGAME_API static UFortAssetManager& Get();
	FORTNITEGAME_API static bool ShouldKeepSoftObjectsAlive();
	FORTNITEGAME_API UFortGameData* GetGameData();
	FORTNITEGAME_API UGameDataBR* GetGameDataBR();
	FORTNITEGAME_API UGameDataCosmetics* GetGameDataCosmetics();
	FORTNITEGAME_API UGameDataCosmeticGating* GetGameDataCosmeticGating();
	FORTNITEGAME_API UGameDataSTW* GetGameDataSTW();

	FORTNITEGAME_API virtual int32 ScanPathsForPrimaryAssets(FPrimaryAssetType PrimaryAssetType, const TArray<FString>& Paths, UClass* BaseClass, bool bHasBlueprintClasses, bool bIsEditorOnly, bool bForceSynchronousScan) override;

private:
	UPrimaryDataAsset* LoadGameData(FPrimaryAssetType Type, const FString& AssetName);
	UPROPERTY()
	TMap<TObjectPtr<UObject>, FName> GCPreventionPool;

	UPROPERTY()
	TArray<FName> DefaultBundleState;

	UPROPERTY()
	TArray<FName> PlatformBundleState;

#if WITH_EDITORONLY_DATA
	UPROPERTY(Config)
	TArray<FName> PostImportMigrationStWDataTables;
#endif

	UPROPERTY()
	TObjectPtr<UFortGameData> GameDataCommon;

	UPROPERTY(Config)
	FString GameDataNameCommon;

	UPROPERTY()
	TObjectPtr<UGameDataCosmetics> GameDataCosmetics;

	UPROPERTY()
	TObjectPtr<UGameDataCosmeticGating> GameDataCosmeticGating;

	UPROPERTY(Config)
	FString GameDataNameCosmetics;

	UPROPERTY(Config)
	FString GameDataNameCosmeticGating;

	UPROPERTY()
	TObjectPtr<UGameDataBR> GameDataBR;

	UPROPERTY(Config)
	FString GameDataNameBR;

	UPROPERTY()
	TObjectPtr<UGameDataSTW> GameDataSTW;

	UPROPERTY(Config)
	FString FastCookTheaterPath;

	UPROPERTY(Config)
	FString PerfMemTheaterPath;

	UPROPERTY(Config)
	FString BROnlyTheaterPath;

	UPROPERTY(Config)
	FString DanceRoyaleMapPath;

#if WITH_EDITORONLY_DATA
	UPROPERTY(Transient)
	FDateTime TimePlayInEditorStarted;
#endif

	UPROPERTY(Config)
	TArray<FFortGameFeatureInstallBundleURLData> GameFeatureInstallBundleURLList;

	UPROPERTY(Transient)
	TMap<FGameplayTag, TScriptInterface<IFortAccountItemDefinitionOverrideManagerInterface>> FortAccountItemDefinitionOverrideManagers;

	ESubGame SubGameMode = ESubGame::Invalid;
	uint8 InitialLoadingState = 0;

};

FORTNITEGAME_API UObject* FortLoadSoftObjectPath(const FSoftObjectPath& Path, bool bLogLoadTime);
FORTNITEGAME_API void FortKeepSoftObjectAlive(UObject* Object);

template<class T>
T* FortGetSoftObject(const TSoftObjectPtr<T>& SoftPtr, bool bLogLoadTime, bool bKeepAlive)
{
	if (SoftPtr.IsNull())
	{
		return nullptr;
	}

	T* Object = SoftPtr.Get();
	if (!Object)
	{
		Object = Cast<T>(FortLoadSoftObjectPath(SoftPtr.ToSoftObjectPath(), bLogLoadTime));
		if (!Object)
		{
			ensure(false);
		}
	}

	if (bKeepAlive)
	{
		FortKeepSoftObjectAlive(Object);
	}

	return Object;
}

UCLASS(Config=FortStreamingData, DefaultConfig, MinimalAPI)
class UFortHLODStreamingData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Config)
	TMap<FName, FWorldHLODStreamingData> WorldData;

	UPROPERTY(Config)
	FWorldHLODStreamingData GlobalData;

};

