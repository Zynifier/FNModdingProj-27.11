// Copyright Epic Games, Inc. All Rights Reserved.

#include "LevelOverlay/FortLevelOverlayManager.h"
#include "Athena/AthenaDeveloperSettings.h"
#include "Athena/FortHLODStaticMeshActor.h"
#include "Athena/FortPlaylistAthena.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "FortGameState.h"
#include "FortWorldManager.h"
#include "FortWorldSettings.h"
#include "FortniteGame.h"
#include "GameFeatureData.h"
#include "GameFeatures/FortGameFeatureAction_AddToPlaylists.h"
#include "GameFeatures/FortGameFeatureData.h"
#include "GameFeaturesProjectPolicies.h"
#include "GameFeaturesSubsystem.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/PackageName.h"
#include "LevelOverlay/FortLevelOverlayConfig.h"
#include "TimerManager.h"

static int32 GFlushLevelStreamingOnServer = 1;
static FAutoConsoleVariableRef CVarFlushLevelStreamingOnServer(
	TEXT("LevelOverlayManager.FlushLevelStreamingOnServer"),
	GFlushLevelStreamingOnServer,
	TEXT("On servers, should we flush level streaming when adding overlays to ensure the overlays are loaded at the same time as the levels they target"),
	ECVF_Default);

static int32 GStreamAtSourcePriority = -1;
static FAutoConsoleVariableRef CVarStreamAtSourcePriority(
	TEXT("LevelOverlayManager.StreamAtSourcePriority"),
	GStreamAtSourcePriority,
	TEXT("If > 0, overlay levels will be streamed at the same priority as the source level "),
	ECVF_Default);

static int32 GLevelStreamingPriority = -1;
static FAutoConsoleVariableRef CVarLevelStreamingPriority(
	TEXT("LevelOverlayManager.LevelStreamingPriority"),
	GLevelStreamingPriority,
	TEXT("If LevelOverlayManager.StreamAtSourcePriority == 0 or the source level is not provided, overlay levels will be streamed at this priority"),
	ECVF_Default);

static void ExecuteDelegateNextTick(const FSimpleDelegate& Callback)
{
	FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Callback](float DeltaTime)
	{
		Callback.ExecuteIfBound();
		return false;
	}));
}

static void CompletePendingUnload(TArray<FFortPendingOverlayUnload>& PendingUnloads, const FFortPendingOverlayUnload& PendingUnload)
{
	const FSimpleDelegate Callback = PendingUnload.OnUnloaded;
	ExecuteDelegateNextTick(Callback);

	const int32 PendingUnloadIndex = PendingUnloads.IndexOfByPredicate([&PendingUnload](const FFortPendingOverlayUnload& Other)
	{
		return Other.Name == PendingUnload.Name && Other.PendingLevels.Num() == PendingUnload.PendingLevels.Num();
	});
	if (PendingUnloadIndex != INDEX_NONE)
	{
		PendingUnloads.RemoveAt(PendingUnloadIndex);
	}
}

static void NotifyOverlayLevelUnloaded(TArray<FFortPendingOverlayUnload>& PendingUnloads, ULevelStreaming* StreamingLevel)
{
	TArray<FFortPendingOverlayUnload> CompletedUnloads;
	for (FFortPendingOverlayUnload& PendingUnload : PendingUnloads)
	{
		if (PendingUnload.PendingLevels.Num() != 0)
		{
			PendingUnload.PendingLevels.Remove(StreamingLevel);
		}

		if (PendingUnload.PendingLevels.Num() == 0)
		{
			CompletedUnloads.Add(PendingUnload);
		}
	}

	for (const FFortPendingOverlayUnload& CompletedUnload : CompletedUnloads)
	{
		ExecuteDelegateNextTick(CompletedUnload.OnUnloaded);

		PendingUnloads.RemoveAll([&CompletedUnload](const FFortPendingOverlayUnload& Other)
		{
			return Other.Name == CompletedUnload.Name && Other.PendingLevels.Num() == CompletedUnload.PendingLevels.Num();
		});
	}
}

static FSoftObjectPath GetWorldSoftObjectPath(const UWorld* InWorld)
{
	if (InWorld->IsPlayInEditor())
	{
		const FString WorldPathName = InWorld->GetPathName();
		return FSoftObjectPath(UWorld::RemovePIEPrefix(WorldPathName));
	}

	return FSoftObjectPath(InWorld);
}

#if WITH_EDITOR
static void GetRegisteredGameFeatureData(UGameFeaturesSubsystem& GameFeaturesSubsystem, TArray<const UGameFeatureData*>& OutGameFeatureData)
{
	for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetDiscoveredPlugins())
	{
		FString PluginURL;
		if (GameFeaturesSubsystem.GetPluginURLByName(Plugin->GetName(), PluginURL))
		{
			if (const UGameFeatureData* GameFeatureData = GameFeaturesSubsystem.GetGameFeatureDataForRegisteredPluginByURL(PluginURL, false))
			{
				OutGameFeatureData.AddUnique(GameFeatureData);
			}
		}
	}
}

static bool IsRegisteredGameFeatureAllowed(UWorld* InWorld, const UFortGameFeatureData* GameFeatureData, const FString& PluginURL)
{
	if (InWorld->WorldType != EWorldType::Editor || !UFortLevelOverlayManager::IsGameFeatureRequiredByEditorPlaylist(GameFeatureData))
	{
		return false;
	}

	FString AllowedPluginURL = PluginURL;
	if (AllowedPluginURL.IsEmpty())
	{
		FString PluginName;
		GameFeatureData->GetPluginName(PluginName);
		UGameFeaturesSubsystem::Get().GetPluginURLByName(PluginName, AllowedPluginURL);
	}

	return UGameFeaturesSubsystem::Get().GetPolicy<UGameFeaturesProjectPolicies>().IsPluginAllowed(AllowedPluginURL);
}
#endif

UFortLevelOverlayManager::UFortLevelOverlayManager(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	OverlaysFolderName = FName(TEXT("Overlays"));
}

UFortLevelOverlayManager* UFortLevelOverlayManager::Get(const UObject* WorldContextObject)
{
	UWorld* LocalWorld = WorldContextObject->GetWorld();
	if (!ensure(LocalWorld))
	{
		return nullptr;
	}

	AFortWorldSettings* FortWorldSettings = Cast<AFortWorldSettings>(LocalWorld->GetWorldSettings(false, false));
	if (!FortWorldSettings)
	{
		return nullptr;
	}

	UFortLevelOverlayManager* LevelOverlayManager = FortWorldSettings->LevelOverlayManager;
	if (!LevelOverlayManager)
	{
		return nullptr;
	}

	return LevelOverlayManager->bTornDown ? nullptr : LevelOverlayManager;
}

void UFortLevelOverlayManager::Initialize(UWorld* InWorld)
{
	World = InWorld;

	FWorldDelegates::LevelAddedToWorld.AddUObject(this, &UFortLevelOverlayManager::OnLevelAddedToWorld);
	FWorldDelegates::LevelRemovedFromWorld.AddUObject(this, &UFortLevelOverlayManager::OnLevelRemovedFromWorld);

	if (World.Get()->WorldType == EWorldType::Editor)
	{
		TSet<const UFortGameFeatureData*> ProcessedGameFeatures;

		TArray<const UGameFeatureData*> ActiveGameFeatureData;
		UGameFeaturesSubsystem::Get().GetGameFeatureDataForActivePlugins(ActiveGameFeatureData);
		for (const UGameFeatureData* GameFeatureData : ActiveGameFeatureData)
		{
			if (const UFortGameFeatureData* FortGameFeatureData = Cast<UFortGameFeatureData>(GameFeatureData))
			{
				ProcessedGameFeatures.Add(FortGameFeatureData);
				AddOverlaysForGameFeature(FortGameFeatureData);
			}
		}

#if WITH_EDITOR
		TArray<const UGameFeatureData*> RegisteredGameFeatureData;
		GetRegisteredGameFeatureData(UGameFeaturesSubsystem::Get(), RegisteredGameFeatureData);
		for (const UGameFeatureData* GameFeatureData : RegisteredGameFeatureData)
		{
			if (const UFortGameFeatureData* FortGameFeatureData = Cast<UFortGameFeatureData>(GameFeatureData))
			{
				if (!ProcessedGameFeatures.Contains(FortGameFeatureData) && IsRegisteredGameFeatureAllowed(InWorld, FortGameFeatureData, FString()))
				{
					AddOverlaysForGameFeature(FortGameFeatureData);
				}
			}
		}
#endif
	}
	else
	{
		TArray<const UGameFeatureData*> ActiveGameFeatureData;
		UGameFeaturesSubsystem::Get().GetGameFeatureDataForActivePlugins(ActiveGameFeatureData);
		for (const UGameFeatureData* GameFeatureData : ActiveGameFeatureData)
		{
			if (const UFortGameFeatureData* FortGameFeatureData = Cast<UFortGameFeatureData>(GameFeatureData))
			{
				AddOverlaysForGameFeature(FortGameFeatureData);
			}
		}
	}
}

void UFortLevelOverlayManager::Deinitialize()
{
	for (FFortPendingOverlayUnload& PendingUnload : PendingUnloads)
	{
		PendingUnload.OnUnloaded.ExecuteIfBound();
	}

	PendingUnloads.Empty();

	FWorldDelegates::LevelAddedToWorld.RemoveAll(this);
	FWorldDelegates::LevelRemovedFromWorld.RemoveAll(this);

	World = nullptr;
	bTornDown = true;
}

void UFortLevelOverlayManager::AddOverlaysForGameFeature(const UFortGameFeatureData* GameFeatureData)
{
	ensure(!bTornDown);

	if (const UFortLevelOverlayConfig* LevelOverlayConfig = GetLevelOverlayConfig(GameFeatureData))
	{
		TArray<FFortSourceWorldAndOverlayWorld> Overlays;
		LevelOverlayConfig->GetOverlayList(Overlays);

		for (const FFortSourceWorldAndOverlayWorld& Overlay : Overlays)
		{
			UWorld* LocalWorld = World.Get();
			if (!Overlay.bServerOnly || (LocalWorld && (IsRunningDedicatedServer() || LocalWorld->GetNetMode() != NM_Client)))
			{
				const FName FeatureName = GameFeatureData->GetPrimaryAssetId().PrimaryAssetName;
				AddOverlay(Overlay, FeatureName);
			}
		}
	}
}

void UFortLevelOverlayManager::RemoveOverlaysForGameFeature(const UFortGameFeatureData* GameFeatureData, const FSimpleDelegate& OnComplete)
{
	ensure(!bTornDown);

	if (const UFortLevelOverlayConfig* LevelOverlayConfig = GetLevelOverlayConfig(GameFeatureData))
	{
		FFortPendingOverlayUnload& PendingUnload = PendingUnloads.AddDefaulted_GetRef();
		PendingUnload.Name = FName(*GameFeatureData->GetPathName());
		PendingUnload.OnUnloaded = OnComplete;

		bool bAnyLevelsPending = false;

		TArray<FFortSourceWorldAndOverlayWorld> Overlays;
		LevelOverlayConfig->GetOverlayList(Overlays);

		for (const FFortSourceWorldAndOverlayWorld& Overlay : Overlays)
		{
			UWorld* LocalWorld = World.Get();
			if (!Overlay.bServerOnly || (LocalWorld && (IsRunningDedicatedServer() || LocalWorld->GetNetMode() != NM_Client)))
			{
				bAnyLevelsPending |= RemoveOverlay(Overlay, PendingUnload);
			}
		}

		if (!bAnyLevelsPending)
		{
			CompletePendingUnload(PendingUnloads, PendingUnload);
		}
	}
	else
	{
		ExecuteDelegateNextTick(OnComplete);
	}
}

void UFortLevelOverlayManager::AddOverlay(const FFortSourceWorldAndOverlayWorld& Overlay, const FName& FeatureName)
{
	ensure(!bTornDown);

	const FSoftObjectPath SourceWorldPath = GetSourceWorldPath(Overlay);
	const bool bSpecifySourceWorld = Overlay.bSpecifySourceWorld;

	if ((!SourceWorldPath.GetLongPackageFName().IsNone() || !bSpecifySourceWorld) && !Overlay.OverlayWorld.ToSoftObjectPath().GetLongPackageFName().IsNone())
	{
		UWorld* LocalWorld = World.Get();
		if (LocalWorld && (bSpecifySourceWorld || LocalWorld->WorldType != EWorldType::Editor))
		{
			const FSoftObjectPath CurrentWorldPath = GetWorldSoftObjectPath(LocalWorld);

			if (SourceWorldPath == CurrentWorldPath || !bSpecifySourceWorld)
			{
				TArray<FFortActiveLevelOverlay>& Overlays = ActiveOverlays.FindOrAdd(FName(*CurrentWorldPath.GetLongPackageName()));
				FFortActiveLevelOverlay& Entry = Overlays.Emplace_GetRef(Overlay.OverlayWorld, FeatureName);
				SpawnOverlayLevel(LocalWorld, Entry, nullptr);
			}
			else
			{
				TArray<FFortActiveLevelOverlay>& Overlays = ActiveOverlays.FindOrAdd(FName(*SourceWorldPath.GetLongPackageName()));
				FFortActiveLevelOverlay& Entry = Overlays.Emplace_GetRef(Overlay.OverlayWorld, FeatureName);

				TArray<ULevelStreaming*> SourceStreamingLevels;
				const FName SourceWorldName(*SourceWorldPath.GetLongPackageName());
				for (ULevelStreaming* StreamingLevel : LocalWorld->GetStreamingLevels())
				{
					if (StreamingLevel)
					{
						const FName StreamingPackageName = StreamingLevel->PackageNameToLoad != NAME_None ? StreamingLevel->PackageNameToLoad : StreamingLevel->GetWorldAssetPackageFName();
						if (SourceWorldName == StreamingPackageName)
						{
							SourceStreamingLevels.Add(StreamingLevel);
						}
					}
				}

				for (ULevelStreaming* SourceStreamingLevel : SourceStreamingLevels)
				{
					SpawnOverlayLevel(LocalWorld, Entry, SourceStreamingLevel);
				}
			}
		}
	}
}

bool UFortLevelOverlayManager::RemoveOverlay(const FFortSourceWorldAndOverlayWorld& Overlay, FFortPendingOverlayUnload& PendingUnload)
{
	ensure(!bTornDown);

	const FSoftObjectPath SourceWorldPath = GetSourceWorldPath(Overlay);
	const bool bSpecifySourceWorld = Overlay.bSpecifySourceWorld;
	bool bLevelPending = false;

	if (!Overlay.OverlayWorld.ToSoftObjectPath().GetLongPackageFName().IsNone())
	{
		FName SourceWorldName;
		if (bSpecifySourceWorld)
		{
			if (!SourceWorldPath.GetLongPackageFName().IsNone())
			{
				SourceWorldName = FName(*SourceWorldPath.GetLongPackageName());
			}
		}
		else
		{
			UWorld* LocalWorld = World.Get();
			if (!LocalWorld)
			{
				return bLevelPending;
			}

			SourceWorldName = FName(*GetWorldSoftObjectPath(LocalWorld).GetLongPackageName());
		}

		if (TArray<FFortActiveLevelOverlay>* Overlays = ActiveOverlays.Find(SourceWorldName))
		{
			const FSoftObjectPath OverlayWorldPath = Overlay.OverlayWorld.ToSoftObjectPath();
			const int32 OverlayIndex = Overlays->IndexOfByPredicate([&OverlayWorldPath](const FFortActiveLevelOverlay& ActiveOverlay)
			{
				return ActiveOverlay.OverlayWorld.ToSoftObjectPath() == OverlayWorldPath;
			});

			if (OverlayIndex != INDEX_NONE)
			{
				for (const TPair<FObjectKey, TWeakObjectPtr<ULevelStreaming>>& OverlayLevel : (*Overlays)[OverlayIndex].OverlayLevels)
				{
					if (ULevelStreaming* OverlayStreamingLevel = OverlayLevel.Value.Get())
					{
						OverlayStreamingLevel->SetShouldBeLoaded(false);
						OverlayStreamingLevel->SetShouldBeVisible(false);
						OverlayStreamingLevel->SetIsRequestingUnloadAndRemoval(true);

						if (OverlayStreamingLevel->GetLevelStreamingState() >= ELevelStreamingState::Loading)
						{
							bLevelPending = true;

							UWorld* OuterWorld = Cast<UWorld>(OverlayStreamingLevel->GetOuter());
							if (OuterWorld && OuterWorld->WorldType == EWorldType::Editor)
							{
								OuterWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
								bLevelPending = false;
							}
							else
							{
								PendingUnload.PendingLevels.Add(OverlayStreamingLevel);
							}
						}
					}
				}

				Overlays->RemoveAt(OverlayIndex);
				if (Overlays->Num() == 0)
				{
					ActiveOverlays.Remove(SourceWorldName);
				}
			}
		}
	}

	return bLevelPending;
}

void UFortLevelOverlayManager::SpawnOverlayLevel(UWorld* InWorld, FFortActiveLevelOverlay& Entry, ULevelStreaming* SourceLevel)
{
	const FSoftObjectPath WorldPath = GetWorldSoftObjectPath(InWorld);
	if (WorldPath == Entry.OverlayWorld.ToSoftObjectPath())
	{
		UE_LOG(LogFortWorld, Error, TEXT("You cannot overlay the persistent level on itself. Level:%s"), *Entry.OverlayWorld.ToString());
		return;
	}

	const FTransform Transform = SourceLevel ? SourceLevel->LevelTransform : FTransform::Identity;
	const EWorldType::Type WorldType = InWorld->WorldType;

	UE_LOG(LogFortWorld, Verbose, TEXT("FortLevelOverlayManager[%s] streaming in %s with transform %s"), WorldType == EWorldType::Editor ? TEXT("Editor") : TEXT("Game"), *Entry.OverlayWorld.ToString(), *Transform.ToString());

	bool bIsLevelInstance = false;
	if (WorldType == EWorldType::Editor && SourceLevel)
	{
		bIsLevelInstance = SourceLevel->GetWorldAssetPackageName().Find(TEXT("_LevelInstance_")) != INDEX_NONE;
	}

	UFortOverlayLevelStreaming* OverlayLevelStreaming = NewObject<UFortOverlayLevelStreaming>(InWorld, NAME_None, RF_Transient | RF_DuplicateTransient | RF_TextExportTransient);

	const bool bTempPackage = SourceLevel && SourceLevel->GetWorldAssetPackageName().StartsWith(TEXT("/Temp/"));

	const FString OverlayPackageName = Entry.OverlayWorld.ToSoftObjectPath().GetLongPackageName();
	const FName OverlayPackageFName(*OverlayPackageName);

	FName StreamingPackageName;
	if ((WorldType != EWorldType::Editor && bTempPackage) || bIsLevelInstance)
	{
		const FVector Translation = Transform.GetTranslation();
		const uint32 TranslationHash = GetTypeHash(FIntVector(FMath::RoundToInt(Translation.X), FMath::RoundToInt(Translation.Y), FMath::RoundToInt(Translation.Z)));
		StreamingPackageName = FName(*FString::Printf(TEXT("/Temp/%08x%s"), TranslationHash, *OverlayPackageName));
	}
	else
	{
		StreamingPackageName = OverlayPackageFName;
	}

	OverlayLevelStreaming->SetWorldAssetByPackageName(StreamingPackageName);

#if WITH_EDITOR
	if (InWorld->IsPlayInEditor())
	{
		OverlayLevelStreaming->RenameForPIE(GEngine->GetWorldContextFromWorldChecked(InWorld).PIEInstance, false);
	}
#endif

#if WITH_EDITOR
	FName FolderPath;
	if (!Entry.FeatureName.IsNone())
	{
		FolderPath = FName(*FString::Printf(TEXT("%s/%s"), *OverlaysFolderName.ToString(), *Entry.FeatureName.ToString()));
	}
	else
	{
		FolderPath = OverlaysFolderName;
	}
	OverlayLevelStreaming->SetFolderPath(FolderPath);

	if (SourceLevel)
	{
		OverlayLevelStreaming->SetShouldBeVisibleInEditor(SourceLevel->GetShouldBeVisibleInEditor());
	}
#endif

	if (WorldType != EWorldType::Editor || bIsLevelInstance)
	{
		OverlayLevelStreaming->PackageNameToLoad = OverlayPackageFName;
	}

	ULevelStreamingDynamic* SourceDynamicLevel = Cast<ULevelStreamingDynamic>(SourceLevel);

	OverlayLevelStreaming->SetShouldBeLoaded(SourceLevel ? SourceLevel->ShouldBeLoaded() : true);
	OverlayLevelStreaming->bShouldBlockOnLoad = false;
	OverlayLevelStreaming->bInitiallyLoaded = SourceDynamicLevel ? SourceDynamicLevel->bInitiallyLoaded : true;
	OverlayLevelStreaming->SetShouldBeVisible(SourceLevel ? SourceLevel->GetShouldBeVisibleFlag() : true);
	OverlayLevelStreaming->bInitiallyVisible = SourceDynamicLevel ? SourceDynamicLevel->bInitiallyVisible : true;

	OverlayLevelStreaming->LevelTransform = Transform;

	if (GStreamAtSourcePriority != 0 && SourceLevel)
	{
		OverlayLevelStreaming->SetPriority(SourceLevel->GetPriority());
	}
	else
	{
		OverlayLevelStreaming->SetPriority(GLevelStreamingPriority);
	}

	Entry.OverlayLevels.Add(FObjectKey(SourceLevel), OverlayLevelStreaming);

	InWorld->AddStreamingLevel(OverlayLevelStreaming);

	if (AFortWorldManager* WorldManager = GetWorldManager(InWorld))
	{
		WorldManager->ResetLevelStreamingIfFailedToLoadAndWorldNotInitialized(FName(*Entry.OverlayWorld.ToSoftObjectPath().GetLongPackageName()));
	}

	if (GFlushLevelStreamingOnServer != 0 && InWorld->IsGameWorld() && (IsRunningDedicatedServer() || InWorld->GetNetMode() != NM_Client))
	{
		const TWeakObjectPtr<UWorld> WeakWorld(InWorld);
		InWorld->GetTimerManager().SetTimerForNextTick([WeakWorld]()
		{
			if (UWorld* LocalWorld = WeakWorld.Get())
			{
				LocalWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
			}
		});
	}
}

void UFortLevelOverlayManager::RegisterHLODActor(AFortHLODSMActor* HLODActor)
{
	LevelHLODActors.FindOrAdd(HLODActor->OverlayLevelName).Add(HLODActor);
}

void UFortLevelOverlayManager::UnregisterHLODActor(AFortHLODSMActor* HLODActor)
{
	LevelHLODActors.FindChecked(HLODActor->OverlayLevelName).RemoveSingle(HLODActor);
}

void UFortLevelOverlayManager::OnLevelAddedToWorld(ULevel* InLevel, UWorld* InWorld)
{
	if (InLevel && InWorld && World == TWeakObjectPtr<UWorld>(InWorld))
	{
		ULevelStreaming* const* FoundStreamingLevel = InWorld->GetStreamingLevels().FindByPredicate([InLevel](const ULevelStreaming* StreamingLevel)
		{
			return StreamingLevel && StreamingLevel->GetLoadedLevel() == InLevel;
		});

		if (FoundStreamingLevel && *FoundStreamingLevel)
		{
			ULevelStreaming* SourceLevel = *FoundStreamingLevel;

			const FName PackageName = SourceLevel->PackageNameToLoad != NAME_None ? SourceLevel->PackageNameToLoad : SourceLevel->GetWorldAssetPackageFName();
			if (TArray<FFortActiveLevelOverlay>* Overlays = ActiveOverlays.Find(PackageName))
			{
				for (FFortActiveLevelOverlay& Overlay : *Overlays)
				{
					if (ULevelStreaming* OverlayLevel = Overlay.FindOverlayLevel(SourceLevel))
					{
						if (!OverlayLevel->ShouldBeLoaded())
						{
							OverlayLevel->SetShouldBeLoaded(true);
							OverlayLevel->SetShouldBeVisible(true);
							OverlayLevel->SetIsRequestingUnloadAndRemoval(false);
						}
					}
					else if (!Overlay.OverlayWorld.ToSoftObjectPath().GetLongPackageFName().IsNone())
					{
						SpawnOverlayLevel(InWorld, Overlay, SourceLevel);
					}
				}
			}
		}
	}
}

void UFortLevelOverlayManager::OnLevelRemovedFromWorld(ULevel* InLevel, UWorld* InWorld)
{
	if (InLevel && InWorld && World == TWeakObjectPtr<UWorld>(InWorld))
	{
		ULevelStreaming* const* FoundStreamingLevel = InWorld->GetStreamingLevels().FindByPredicate([InLevel](const ULevelStreaming* StreamingLevel)
		{
			return StreamingLevel && StreamingLevel->GetLoadedLevel() == InLevel;
		});

		if (FoundStreamingLevel && *FoundStreamingLevel)
		{
			ULevelStreaming* SourceLevel = *FoundStreamingLevel;

			const FName PackageName = SourceLevel->PackageNameToLoad != NAME_None ? SourceLevel->PackageNameToLoad : SourceLevel->GetWorldAssetPackageFName();
			if (TArray<FFortActiveLevelOverlay>* Overlays = ActiveOverlays.Find(PackageName))
			{
				for (FFortActiveLevelOverlay& Overlay : *Overlays)
				{
					if (ULevelStreaming* OverlayLevel = Overlay.FindOverlayLevel(SourceLevel))
					{
						OverlayLevel->SetShouldBeLoaded(false);
						OverlayLevel->SetShouldBeVisible(false);
						OverlayLevel->SetIsRequestingUnloadAndRemoval(true);

						if (InWorld->WorldType == EWorldType::Editor)
						{
							InWorld->FlushLevelStreaming(EFlushLevelStreamingType::Full);
						}
					}

					Overlay.OverlayLevels.Remove(FObjectKey(SourceLevel));
				}
			}

			NotifyOverlayLevelUnloaded(PendingUnloads, SourceLevel);
		}
	}
}

const UFortLevelOverlayConfig* UFortLevelOverlayManager::GetLevelOverlayConfig(const UFortGameFeatureData* GameFeatureData)
{
	return GameFeatureData->LevelOverlayConfig.LoadSynchronous();
}

FSoftObjectPath UFortLevelOverlayManager::GetSourceWorldPath(const FFortSourceWorldAndOverlayWorld& Overlay)
{
#if WITH_EDITORONLY_DATA
	return Overlay.SourceWorld.ToSoftObjectPath();
#else
	return FSoftObjectPath(Overlay.SourceWorldString);
#endif
}

AFortWorldManager* UFortLevelOverlayManager::GetWorldManager(const UObject* WorldContextObject)
{
	UWorld* ContextWorld = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!ContextWorld)
	{
		return nullptr;
	}

	AFortGameState* FortGameState = Cast<AFortGameState>(ContextWorld->GetGameState());
	return FortGameState ? FortGameState->WorldManager : nullptr;
}

UFortOverlayLevelStreaming::UFortOverlayLevelStreaming(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	if (!IsTemplate())
	{
		OnLevelShown.AddDynamic(this, &UFortOverlayLevelStreaming::OnOverlayLevelVisibiltyChanged);
		OnLevelHidden.AddDynamic(this, &UFortOverlayLevelStreaming::OnOverlayLevelVisibiltyChanged);
	}
}

void UFortOverlayLevelStreaming::OnOverlayLevelVisibiltyChanged()
{
	if (GetLoadedLevel())
	{
		FString LevelPackageName = GetWorldAssetPackageName();
		if (GetOuterUWorld()->IsPlayInEditor())
		{
			LevelPackageName = UWorld::RemovePIEPrefix(LevelPackageName);
		}

		if (UFortLevelOverlayManager* LevelOverlayManager = UFortLevelOverlayManager::Get(GetTypedOuter<UWorld>()))
		{
			const FName LevelName(*LevelPackageName);

			static const TArray<TObjectPtr<AFortHLODSMActor>> NoHLODActors;
			const TArray<TObjectPtr<AFortHLODSMActor>>* FoundHLODActors = LevelOverlayManager->LevelHLODActors.Find(LevelName);
			const TArray<TObjectPtr<AFortHLODSMActor>>& HLODActors = FoundHLODActors ? *FoundHLODActors : NoHLODActors;

			for (AFortHLODSMActor* HLODActor : HLODActors)
			{
				HLODActor->SetHLODVisibility(!GetLoadedLevel()->bIsVisible);
			}
		}
	}
}

#if WITH_EDITOR
bool UFortLevelOverlayManager::IsGameFeatureRequiredByEditorPlaylist(const UGameFeatureData* GameFeatureData)
{
	const UAthenaDeveloperSettings* AthenaDeveloperSettings = GetDefault<UAthenaDeveloperSettings>();
	UFortPlaylistAthena* Playlist = nullptr;
	if (AthenaDeveloperSettings)
	{
		TSoftObjectPtr<UFortPlaylistAthena> PlaylistPtr = AthenaDeveloperSettings->Playlist;
		if (!PlaylistPtr.ToSoftObjectPath().GetLongPackageFName().IsNone())
		{
			const FString PlaylistPackageName = PlaylistPtr.ToSoftObjectPath().GetLongPackageName();

			FString MountPointRoot;
			if (PlaylistPackageName.StartsWith(TEXT("/"), ESearchCase::CaseSensitive))
			{
				const int32 RootEnd = PlaylistPackageName.Find(TEXT("/"), ESearchCase::CaseSensitive, ESearchDir::FromStart, 1);
				if (RootEnd != INDEX_NONE)
				{
					MountPointRoot = PlaylistPackageName.Left(RootEnd + 1);
				}
			}

			if (!MountPointRoot.IsEmpty())
			{
				Playlist = FPackageName::MountPointExists(MountPointRoot) ? PlaylistPtr.LoadSynchronous() : nullptr;
			}
		}
	}

	if (!Playlist && GIsEditor)
	{
		const FName DefaultPlaylistName(TEXT("Playlist_DefaultSolo"));
		const FString DefaultPlaylistPath = FString::Printf(TEXT("/Game/Athena/Playlists/%s.%s"), *DefaultPlaylistName.ToString(), *DefaultPlaylistName.ToString());
		Playlist = Cast<UFortPlaylistAthena>(StaticLoadObject(UFortPlaylistAthena::StaticClass(), nullptr, *DefaultPlaylistPath));
	}

	if (Playlist)
	{
		FString PluginName;
		GameFeatureData->GetPluginName(PluginName);

		for (UGameFeatureAction* Action : GameFeatureData->GetActions())
		{
			if (UFortGameFeatureAction_AddToPlaylists* AddToPlaylists = Cast<UFortGameFeatureAction_AddToPlaylists>(Action))
			{
				TArray<FName> PluginNamesToActivate;
				if (AddToPlaylists->bActivateSelf)
				{
					if (const UGameFeatureData* OwningGameFeatureData = AddToPlaylists->GetGameFeatureData())
					{
						FString OwningPluginName;
						OwningGameFeatureData->GetPluginName(OwningPluginName);
						if (!OwningPluginName.IsEmpty())
						{
							PluginNamesToActivate.Add(FName(*OwningPluginName));
						}
					}
				}
				PluginNamesToActivate.Append(AddToPlaylists->OptionalAdditionalPluginsToActivate);

				if (PluginNamesToActivate.Contains(FName(*PluginName)))
				{
					if (!AddToPlaylists->PlaylistQuery.IsEmpty() && AddToPlaylists->PlaylistQuery.Matches(Playlist->GameplayTagContainer))
					{
						return true;
					}
				}
			}
		}

		for (const FString& BuiltInGameFeaturePlugin : Playlist->BuiltInGameFeaturePluginsToLoad)
		{
			if (BuiltInGameFeaturePlugin == PluginName)
			{
				return true;
			}
		}
	}

	return false;
}
#endif
