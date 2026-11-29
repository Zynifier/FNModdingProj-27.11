// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortAssetManager.h"
#include "Athena/GameDataBR.h"
#include "Cosmetics/GameDataCosmetics.h"
#include "Cosmetics/Gating/GameDataCosmeticGating.h"
#include "Engine/Engine.h"
#include "Engine/StreamableManager.h"
#include "FortGameData.h"
#include "FortniteGame.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopeLock.h"
#include "Misc/ScopedSlowTask.h"
#include "ProfilingDebugging/ScopedTimers.h"
#include "STW/GameDataSTW.h"
#include "UObject/GCObject.h"

namespace
{
	class FFortGCPreventionPool : public FGCObject
	{
	public:
		static FFortGCPreventionPool& Get()
		{
			static FFortGCPreventionPool Instance;
			return Instance;
		}

		void Add(UObject* Object)
		{
			FScopeLock Lock(&CriticalSection);
			if (!bStartupComplete)
			{
				StartupObjects.Add(Object);
			}
			else if (!StartupObjects.Contains(Object))
			{
				LateObjects.Add(Object);
			}
		}

		virtual void AddReferencedObjects(FReferenceCollector& Collector) override
		{
			FScopeLock Lock(&CriticalSection);
			Collector.AddReferencedObjects(StartupObjects);
			Collector.AddReferencedObjects(LateObjects);
		}

		virtual FString GetReferencerName() const override
		{
			return TEXT("FFortGCPreventionPool");
		}

	private:
		FCriticalSection CriticalSection;
		TSet<TObjectPtr<UObject>> StartupObjects;
		TSet<TObjectPtr<UObject>> LateObjects;
		bool bStartupComplete = false;
	};
}

UObject* FortLoadSoftObjectPath(const FSoftObjectPath& Path, bool bLogLoadTime)
{
	if (Path.IsNull())
	{
		return nullptr;
	}

	static const bool bShowDelayLoadTimes = FParse::Param(FCommandLine::Get(), TEXT("ShowDelayLoadTimes"));

	FScopeLogTime* LogTime = nullptr;
	if (bLogLoadTime && bShowDelayLoadTimes)
	{
		LogTime = new FScopeLogTime(*FString::Printf(TEXT("Loaded delay-load asset %s"), *Path.ToString()), nullptr, FScopeLogTime::ScopeLog_Seconds);
	}

	UObject* Object;
	if (UAssetManager::IsInitialized())
	{
		Object = UAssetManager::GetStreamableManager().LoadSynchronous(Path, false, nullptr);
	}
	else
	{
		Object = Path.TryLoad();
	}

	delete LogTime;
	return Object;
}

void FortKeepSoftObjectAlive(UObject* Object)
{
	FFortGCPreventionPool::Get().Add(Object);
}

UFortAssetManager& UFortAssetManager::Get()
{
	UFortAssetManager* Manager = nullptr;
	if (GEngine && GEngine->AssetManager)
	{
		Manager = Cast<UFortAssetManager>(GEngine->AssetManager);
	}

	if (!Manager)
	{
		UE_LOG(LogFort, Fatal, TEXT("Invalid AssetManager class used, must be UFortAssetManager"));
		Manager = NewObject<UFortAssetManager>(GetTransientPackage());
	}

	return *Manager;
}

bool UFortAssetManager::ShouldKeepSoftObjectsAlive()
{
	return !GIsBuildMachine;
}

UPrimaryDataAsset* UFortAssetManager::LoadGameData(FPrimaryAssetType Type, const FString& AssetName)
{
	UPrimaryDataAsset* Result = nullptr;

	if (AssetName.Len() > 0)
	{
		FScopedSlowTask SlowTask(1.0f, NSLOCTEXT("FortEditor", "BeginLoadingGameDataTask", "Loading GameData"), true, *GWarn);
		SlowTask.MakeDialog(false, true);

		UE_LOG(LogFort, Log, TEXT("Loading GameData: %s ..."), *AssetName);

		FScopeLogTime LogTime(TEXT("    ... GameData loaded!"), nullptr, FScopeLogTime::ScopeLog_Seconds);

		if (GIsEditor)
		{
			Result = LoadObject<UPrimaryDataAsset>(nullptr, *AssetName);
			LoadPrimaryAssetsWithType(Type, TArray<FName>(), FStreamableDelegate(), 0);
		}
		else
		{
			TSharedPtr<FStreamableHandle> Handle = LoadPrimaryAssetsWithType(Type, DefaultBundleState, FStreamableDelegate(), 0);
			if (Handle.IsValid())
			{
				Handle->WaitUntilComplete(0.0f, false);
				Result = Cast<UPrimaryDataAsset>(Handle->GetLoadedAsset());
			}
		}
	}

	if (!Result)
	{
		UE_LOG(LogFort, Fatal, TEXT("Failed to load GameData asset at %s. Type %s. This is not recoverable and likely means you do not have the correct data to run Fortnite."), *AssetName, *Type.ToString());
	}

	return Result;
}

UFortGameData* UFortAssetManager::GetGameData()
{
	if (!GameDataCommon)
	{
		GameDataCommon = Cast<UFortGameData>(LoadGameData(UFortGameData::StaticClass()->GetFName(), GameDataNameCommon));
	}
	return GameDataCommon;
}

UGameDataBR* UFortAssetManager::GetGameDataBR()
{
	if (!GameDataBR)
	{
		GameDataBR = Cast<UGameDataBR>(LoadGameData(UGameDataBR::StaticClass()->GetFName(), GameDataNameBR));
	}
	return GameDataBR;
}

UGameDataCosmetics* UFortAssetManager::GetGameDataCosmetics()
{
	if (!GameDataCosmetics)
	{
		GameDataCosmetics = Cast<UGameDataCosmetics>(LoadGameData(UGameDataCosmetics::StaticClass()->GetFName(), GameDataNameCosmetics));
	}
	return GameDataCosmetics;
}

UGameDataCosmeticGating* UFortAssetManager::GetGameDataCosmeticGating()
{
	if (!GameDataCosmeticGating)
	{
		GameDataCosmeticGating = Cast<UGameDataCosmeticGating>(LoadGameData(UGameDataCosmeticGating::StaticClass()->GetFName(), GameDataNameCosmeticGating));
	}
	return GameDataCosmeticGating;
}

UGameDataSTW* UFortAssetManager::GetGameDataSTW()
{
	if (!GameDataSTW)
	{
		const FPrimaryAssetType Type = UGameDataSTW::StaticClass()->GetFName();

		TSharedPtr<FStreamableHandle> Handle = LoadPrimaryAssetsWithType(Type, DefaultBundleState, FStreamableDelegate(), 0);
		if (Handle.IsValid())
		{
			Handle->WaitUntilComplete(0.0f, false);
			GameDataSTW = Cast<UGameDataSTW>(Handle->GetLoadedAsset());
			ensure(GameDataSTW);
		}
		else
		{
			TArray<UObject*> Objects;
			GetPrimaryAssetObjectList(Type, Objects);
			if (Objects.Num() > 0)
			{
				ensure(Objects.Num() == 1);
				GameDataSTW = Cast<UGameDataSTW>(Objects[0]);
				ensure(GameDataSTW);
			}
		}

		if (!GameDataSTW)
		{
			GameDataSTW = NewObject<UGameDataSTW>(GetTransientPackage());
		}
	}
	return GameDataSTW;
}

int32 UFortAssetManager::ScanPathsForPrimaryAssets(FPrimaryAssetType PrimaryAssetType, const TArray<FString>& Paths, UClass* BaseClass, bool bHasBlueprintClasses, bool bIsEditorOnly, bool bForceSynchronousScan)
{
	const bool bEditorAsyncScan = GIsEditor && !GIsBuildMachine;

	if (bForceSynchronousScan || !bEditorAsyncScan)
	{
		const double StartTime = FPlatformTime::Seconds();
		const int32 Result = Super::ScanPathsForPrimaryAssets(PrimaryAssetType, Paths, BaseClass, bHasBlueprintClasses, bIsEditorOnly, bForceSynchronousScan);
		const double Elapsed = FPlatformTime::Seconds() - StartTime;
		if (Elapsed > 1.0)
		{
			UE_LOG(LogFort, Display, TEXT("ScanPathsForPrimaryAssets took %.2f seconds to scan '%s'. Reduce the number of assets in it's scan paths or make a subfolder"), Elapsed, *PrimaryAssetType.ToString());
		}
		return Result;
	}

	return Super::ScanPathsForPrimaryAssets(PrimaryAssetType, Paths, BaseClass, bHasBlueprintClasses, bIsEditorOnly, false);
}
