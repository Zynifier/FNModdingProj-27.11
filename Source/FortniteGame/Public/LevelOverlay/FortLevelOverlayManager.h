// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/LevelStreamingDynamic.h"
#include "UObject/NoExportTypes.h"
#include "UObject/ObjectKey.h"
#include "UObject/SoftObjectPtr.h"
#include "FortLevelOverlayManager.generated.h"

class AFortHLODSMActor;
class AFortWorldManager;
class UFortGameFeatureData;
class UGameFeatureData;
class UFortLevelOverlayConfig;
class ULevel;
class ULevelStreaming;
class UWorld;
struct FFortSourceWorldAndOverlayWorld;

struct FFortPendingOverlayUnload
{
	FName Name;

	FSimpleDelegate OnUnloaded;

	TSet<TWeakObjectPtr<ULevelStreaming>> PendingLevels;
};

struct FFortActiveLevelOverlay
{
	FFortActiveLevelOverlay(const TSoftObjectPtr<UWorld>& InOverlayWorld, const FName& InFeatureName)
		: OverlayWorld(InOverlayWorld)
		, FeatureName(InFeatureName)
	{
	}

	ULevelStreaming* FindOverlayLevel(const ULevelStreaming* SourceLevel) const
	{
		const TWeakObjectPtr<ULevelStreaming>* OverlayLevel = OverlayLevels.Find(FObjectKey(SourceLevel));
		return OverlayLevel ? OverlayLevel->Get() : nullptr;
	}

	TSoftObjectPtr<UWorld> OverlayWorld;

	TMap<FObjectKey, TWeakObjectPtr<ULevelStreaming>> OverlayLevels;

	FName FeatureName;
};

UCLASS(MinimalAPI)
class UFortLevelOverlayManager : public UObject
{
	GENERATED_BODY()

public:
	UFortLevelOverlayManager(const FObjectInitializer& ObjectInitializer);

	static FORTNITEGAME_API UFortLevelOverlayManager* Get(const UObject* WorldContextObject);

	void Initialize(UWorld* InWorld);

	void Deinitialize();

	FORTNITEGAME_API void AddOverlaysForGameFeature(const UFortGameFeatureData* GameFeatureData);

	FORTNITEGAME_API void RemoveOverlaysForGameFeature(const UFortGameFeatureData* GameFeatureData, const FSimpleDelegate& OnComplete);

	FORTNITEGAME_API void AddOverlay(const FFortSourceWorldAndOverlayWorld& Overlay, const FName& FeatureName);

	FORTNITEGAME_API void RegisterHLODActor(AFortHLODSMActor* HLODActor);

	FORTNITEGAME_API void UnregisterHLODActor(AFortHLODSMActor* HLODActor);

private:
	bool RemoveOverlay(const FFortSourceWorldAndOverlayWorld& Overlay, FFortPendingOverlayUnload& PendingUnload);

	void SpawnOverlayLevel(UWorld* InWorld, FFortActiveLevelOverlay& Entry, ULevelStreaming* SourceLevel);

	void OnLevelAddedToWorld(ULevel* InLevel, UWorld* InWorld);

	void OnLevelRemovedFromWorld(ULevel* InLevel, UWorld* InWorld);

	static const UFortLevelOverlayConfig* GetLevelOverlayConfig(const UFortGameFeatureData* GameFeatureData);

	static FSoftObjectPath GetSourceWorldPath(const FFortSourceWorldAndOverlayWorld& Overlay);

	static AFortWorldManager* GetWorldManager(const UObject* WorldContextObject);

#if WITH_EDITOR
	static bool IsGameFeatureRequiredByEditorPlaylist(const UGameFeatureData* GameFeatureData);
#endif

	friend class UFortOverlayLevelStreaming;

	TArray<FFortPendingOverlayUnload> PendingUnloads;

	TWeakObjectPtr<UWorld> World;

	TMap<FName, TArray<FFortActiveLevelOverlay>> ActiveOverlays;

	bool bTornDown;

	TMap<FName, TArray<TObjectPtr<AFortHLODSMActor>>> LevelHLODActors;

	FName OverlaysFolderName;
};

UCLASS(MinimalAPI)
class UFortOverlayLevelStreaming : public ULevelStreamingDynamic
{
	GENERATED_BODY()

public:
	UFortOverlayLevelStreaming(const FObjectInitializer& ObjectInitializer);

private:
	UFUNCTION()
	void OnOverlayLevelVisibiltyChanged();

};
