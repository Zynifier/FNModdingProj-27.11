// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/FortGameModeAthena.h"
#include "Athena/FortGameStateAthena.h"
#include "Athena/FortMutatorListComponent.h"
#include "Athena/FortPlayerControllerAthena.h"
#include "Athena/FortPlayerStateAthena.h"
#include "Athena/FortReplaySpectatorAthena.h"
#include "Athena/FortTeamInfoAthena.h"
#include "Athena/Modifiers/FortAthenaMutator.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortWorldSettings.h"
#include "FortniteGame.h"
#include "HAL/IConsoleManager.h"
#include "Online/FortGameSessionDedicatedAthena.h"
#include "Player/FortLiveBroadcastController.h"
#include "Player/FortLiveSpectatorController.h"
#include "Player/FortSpectateAFriendController.h"
#include "UI/FortUIPvP.h"

AFortGameModeAthena::AFortGameModeAthena(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CurrentPlaylistId = -1;
	CurrentPlaylistName = NAME_None;
	GameModeSessionString = TEXT("FORTATHENA");
	GameStateClass = AFortGameStateAthena::StaticClass();
	PlayerControllerClass = AFortPlayerControllerAthena::StaticClass();
	PlayerStateClass = AFortPlayerStateAthena::StaticClass();
	HUDClass = AFortUIPvP::StaticClass();
	SpectateAFriendPlayerControllerClass = AFortSpectateAFriendController::StaticClass();
	LiveBroadcastPlayerControllerClass = AFortLiveBroadcastController::StaticClass();
	ReplaySpectatorPlayerControllerClass = AFortReplaySpectatorAthena::StaticClass();
	NumTeams = 100;
	TeamInfoClass = AFortTeamInfoAthena::StaticClass();
	bDisable3DVoiceChat = false;
	MaxPlayerCount = 100;
	AlivePlayers.Reserve(MaxPlayerCount);
	AliveBots.Reserve(MaxPlayerCount);
	bUnknownFlag4616_2 = false;
	bAttemptedTeamChange = false;
	bPlaylistDataLoaded = false;
	bPlaylistHotfixChangedGCDisabling = false;
	PlaylistHotfixOriginalGCFrequency = -1.0f;
	PlaylistEnableBots = FScalableFloat(1.0f);
	PlaylistEnableBotSpectate = FScalableFloat(1.0f);
	PlaylistEnableBotDynamicELO = FScalableFloat(1.0f);
	bInitBeaconAtInitGame = false;
	OrphanedServerCheckTime = 600.0f;
	FailedToStartMatchTimeout = 120.0f;
	ForceKickAfterDeathTime = 0.0f;
	ForceKickAfterDeathMode = EForceKickAfterDeathMode::Disabled;
	bRemoveFromSquadOnLogout = false;
	bOverrideRotationOnRestartPlayer = false;
	bEnableNotifications = false;
	bEnableReplicationGraph = true;
	OverloadedInitialConnectTimeout = 90.0f;
	bAllowSpectateAfterDeath = true;
	bUseRandomTimeOfDay = true;
	bEnableRecentPlayersUpdates = false;
	InactivePlayerStateLifeSpan = 0.0f;
	MaxInactivePlayers = 100;
	AssociatedSubGame = ESubGame::Athena;
	bEnableMatchmakingRatingUpdateV2 = true;
	MaxActiveAIActors = -1;
	bContainersForceTossLoot = true;
	MutatorListComponent = CreateDefaultSubobject<UFortMutatorListComponent>(TEXT("MutatorList"));
	bMapInfoInitialized = false;
	bAllGameplayModifiersRegistered = false;
	bAlwaysIncludeDisconnectedTeammates = false;
	bIncludeDisconnectedTeammatesFromAircraftPhase = true;
	bEnableSendingIndividualTournamentScoresOnLogout = true;
	MaxOpenInventoryLockFailRetries = 3;
	OpenInventoryRetryTime = 5.0f;
	KillStreakTime = FScalableFloat(4.5f);
	bUseSkydiveLeader = false;
	bUseSkydiveLeaderInSplitScreen = true;
	EndGameKickPlayersDelay_NoIGMM = 60.0f;
	EndGameKickPlayersDelay_IGMM = 120.0f;
	EventStatSubmitAttempts = 10;
	DDoSDetectionMatchInvalidationCount = 100;
	DDoSDetectionMatchInvalidationEvalDurationSeconds = 5.0f;
	bLockMobilePlayersToTouchInSwitchPool = false;
}

TSubclassOf<AGameSession> AFortGameModeAthena::GetGameSessionClass() const
{
	if (IsRunningDedicatedServer())
	{
		return AFortGameSessionDedicatedAthena::StaticClass();
	}

	return Super::GetGameSessionClass();
}

void AFortGameModeAthena::AddAIClassToReplicationGraph(TSubclassOf<AFortPawn> NewAIClass) const
{
}

void AFortGameModeAthena::AddContentKeysToGameState()
{
}

void AFortGameModeAthena::AddMutatorToList(AFortGameplayMutator* Mutator)
{
}

void AFortGameModeAthena::EnableGameplayMutator(FGameplayTag MutatorTag, bool bEnable)
{
}

AFortGameplayMutator* AFortGameModeAthena::GetGameplayMutator(FGameplayTag MutatorTag)
{
	return nullptr;
}

AFortGameplayMutator* AFortGameModeAthena::GetMutatorByClass_Implementation(const AActor* ContextActor, TSubclassOf<AFortGameplayMutator> MutatorClass)
{
	return nullptr;
}

bool AFortGameModeAthena::GetPlaylistEnableBots() const
{
	return false;
}

void AFortGameModeAthena::GetSquadIds(TArray<uint8>& SquadIds)
{
}

void AFortGameModeAthena::GetSquadIdsOfNonSolos(TArray<uint8>& SquadsWithNonSolos)
{
}

void AFortGameModeAthena::GetSquadMembers(uint8 SquadId, TArray<AFortPlayerStateAthena*>& SquadMembers)
{
}

TSubclassOf<AActor> AFortGameModeAthena::GetVehicleClassOverride(TSubclassOf<AActor> DefaultVehicleClass) const
{
	return TSubclassOf<AActor>();
}

bool AFortGameModeAthena::HavePlaylistLootTablesBeenApplied() const
{
	return false;
}

bool AFortGameModeAthena::IsMapInfoInitialized() const
{
	return false;
}

void AFortGameModeAthena::OnCheckForOrphanedServer(bool bFromPlayerLogout, bool bConsiderPendingPlayers)
{
}

void AFortGameModeAthena::OnEndGameKickPlayers()
{
}

void AFortGameModeAthena::RemoveAllLootFromWorld(UObject* WorldContext, int32 ContainersPerIteration, int32 PickupsPerIteration, float TimeBetweenIterations, bool bProcessContainersAndPickupsConcurrently)
{
}

void AFortGameModeAthena::RemoveMutatorFromList(AFortGameplayMutator* Mutator)
{
}

void AFortGameModeAthena::SetTimeOfDayManagerGameplayOverride(TSubclassOf<AInfo> TimeOfDayManagerClass)
{
	AFortGameStateAthena* FortGameStateAthena = GetGameState<AFortGameStateAthena>();
	if (FortGameStateAthena && FortGameStateAthena->IsPlaygroundOrCreativePlaylist())
	{
		UE_LOG(LogFort, Warning, TEXT("AFortGameModeAthena::SetTimeOfDayManagerGameplayOverride is not allowed in playgrounds or creative until their use of time of day managers is refactored"));
		return;
	}

	if (TimeOfDayManagerGameplayOverride != TimeOfDayManagerClass)
	{
		TimeOfDayManagerGameplayOverride = TimeOfDayManagerClass;

		if (AFortWorldSettings* FortWorldSettings = Cast<AFortWorldSettings>(GetWorld()->GetWorldSettings()))
		{
			FortWorldSettings->RespawnTimeOfDayManager();
		}
	}
}

TSubclassOf<AInfo> AFortGameModeAthena::GetTimeOfDayManagerClass() const
{
	if (TimeOfDayManagerGameplayOverride)
	{
		return TimeOfDayManagerGameplayOverride;
	}

	if (AFortGameStateAthena* FortGameStateAthena = GetGameState<AFortGameStateAthena>())
	{
		if (UFortPlaylistAthena* Playlist = FortGameStateAthena->GetCurrentPlaylist())
		{
			return Playlist->GetTimeOfDayManagerClass();
		}
	}

	return nullptr;
}

bool AFortGameModeAthena::ShouldForceSpawnInsideOfVolume() const
{
	return false;
}

void AFortGameModeAthena::StopRemovingAllLoot(UObject* WorldContext, bool bImmediateCleanup)
{
}

void AFortGameModeAthena::UpdateLootForBuildingContainers()
{
}

void AFortGameModeAthena::UpdateToNewLootTables()
{
}

void AFortGameModeAthena::UpdateToNewLootTablesAsync()
{
}

void AFortGameModeAthena::HandleMatchHasStarted()
{
	UE_LOG(LogFort, Log, TEXT("AFortGameModeAthena::HandleMatchHasStarted: NumPlayers: %i"), GetNumPlayers());

	FTimerManager& TimerManager = GetWorldTimerManager();
	if (TimerManager.TimerExists(FailedToStartMatchTimerHandle))
	{
		TimerManager.ClearTimer(FailedToStartMatchTimerHandle);
	}
	FailedToStartMatchTimerHandle.Invalidate();

	UWorld* World = GetWorld();
	if (!World->IsPlayInEditor() && GetNumPlayers() == 0 && OrphanedServerCheckTime > 0.0f)
	{
		GetWorldTimerManager().SetTimer(OrphanedServerCheckTimerHandle, FTimerDelegate::CreateUObject(this, &AFortGameModeAthena::OnCheckForOrphanedServer, false, true), OrphanedServerCheckTime, false, -1.0f);
	}

	AFortGameStateAthena* FortGameStateAthena = GetGameState<AFortGameStateAthena>();
	if (FortGameStateAthena)
	{
		UFortPlaylistAthena* Playlist = FortGameStateAthena->GetCurrentPlaylist();
		TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = FortGameStateAthena->GetTimeOfDayManager();
		if (TimeOfDayManager.GetObject() && TimeOfDayManager.GetInterface())
		{
			bool bFoundPlaylistOverride = false;
			if (Playlist)
			{
				for (const FTimeOfDayOverride& TimeOfDayOverride : TimeOfDayOverrideList)
				{
					if (TimeOfDayOverride.PlaylistName == Playlist->PlaylistName)
					{
						TimeOfDayManager->SetTimeOfDay(TimeOfDayOverride.TimeOfDay);
						TimeOfDayManager->SetTimeOfDaySpeed(TimeOfDayOverride.TimeOfDaySpeed);
						bFoundPlaylistOverride = true;
					}
				}
			}

			if (!bFoundPlaylistOverride)
			{
				bool bRandomTimeOfDay = false;
				float TimeOfDay = 0.0f;
				float TimeOfDaySpeed = 0.0f;
				if (FortGameStateAthena->GetMutatorTimeOfDayOverride(bRandomTimeOfDay, TimeOfDay, TimeOfDaySpeed))
				{
					if (bRandomTimeOfDay)
					{
						TimeOfDay = static_cast<float>(FMath::Rand() & 0x7FFF) * 0.00073213904f;
					}

					TimeOfDayManager->SetTimeOfDay(TimeOfDay);
					TimeOfDayManager->SetTimeOfDaySpeed(TimeOfDaySpeed);
				}
				else if (bUseRandomTimeOfDay)
				{
					TimeOfDayManager->SetTimeOfDay(static_cast<float>(FMath::Rand() & 0x7FFF) * 0.00073213904f);
				}
			}
		}
	}

	Super::HandleMatchHasStarted();
}

void AFortGameModeAthena::OnPlaylistDataLoaded()
{
	AFortGameStateAthena* FortGameStateAthena = GetGameState<AFortGameStateAthena>();
	if (!FortGameStateAthena)
	{
		return;
	}

	UFortPlaylistAthena* Playlist = FortGameStateAthena->GetCurrentPlaylist();
	if (!Playlist)
	{
		return;
	}

	UE_LOG(LogFort, Log, TEXT("PLAYLIST: Playlist Object finished loading its assets and GameMode can now use the assets AFortGameModeAthena::OnPlaylistDataLoaded(), PlaylistName is %s (Server Only)"), *Playlist->PlaylistName.ToString());

	bPlaylistDataLoaded = true;

	if (Playlist->ForceKickAfterDeathMode != EForceKickAfterDeathMode::Disabled)
	{
		ForceKickAfterDeathMode = Playlist->ForceKickAfterDeathMode;
		ForceKickAfterDeathTime = Playlist->ForceKickAfterDeathTime;
	}
	bRemoveFromSquadOnLogout = Playlist->bRemoveFromSquadOnLogout;

	TSubclassOf<AInfo> TimeOfDayManagerClass = GetTimeOfDayManagerClass();
	if (TimeOfDayManagerClass)
	{
		if (AFortWorldSettings* FortWorldSettings = Cast<AFortWorldSettings>(GetWorld()->GetWorldSettings()))
		{
			FortWorldSettings->RespawnTimeOfDayManager();
		}
	}

	IConsoleVariable* GCTimeBetweenPurgingCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("gc.TimeBetweenPurgingPendingKillObjects"), true);

	bool bFoundGCOverride = false;
	for (const FGCSettingsOverride& GCSettingsOverride : GCSettingsOverrideList)
	{
		if (GCSettingsOverride.PlaylistName == Playlist->PlaylistName)
		{
			if (bDisableGCOnServerDuringMatch)
			{
				if (GCSettingsOverride.bEnableGCOnServerDuringMatch)
				{
					bPlaylistHotfixChangedGCDisabling = true;
					bDisableGCOnServerDuringMatch = false;
					UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being ENABLED during match by HOTFIX for Playlist: %s, bDisableGCOnServerDuringMatch is now set to FALSE!"), *Playlist->PlaylistName.ToString());
				}
			}
			else if (!GCSettingsOverride.bEnableGCOnServerDuringMatch)
			{
				bPlaylistHotfixChangedGCDisabling = true;
				bDisableGCOnServerDuringMatch = true;
				UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being DISABLED during match by HOTFIX for Playlist: %s, bDisableGCOnServerDuringMatch is now set to TRUE!"), *Playlist->PlaylistName.ToString());
			}

			if (GCSettingsOverride.GCFrequency <= 0.0f)
			{
				UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being overridden by HOTFIX for Playlist: %s, but is leaving frequency at DEFAULT of %f"), *Playlist->PlaylistName.ToString(), GCTimeBetweenPurgingCVar->GetFloat());
			}
			else
			{
				PlaylistHotfixOriginalGCFrequency = GCTimeBetweenPurgingCVar->GetFloat();
				GCTimeBetweenPurgingCVar->Set(GCSettingsOverride.GCFrequency, ECVF_SetByConsole);
				UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being overridden by HOTFIX for Playlist: %s, and is setting it to %f"), *Playlist->PlaylistName.ToString(), GCSettingsOverride.GCFrequency);
			}

			bFoundGCOverride = true;
		}
	}

	if (!bFoundGCOverride)
	{
		if (Playlist->GarbageCollectionFrequency <= 0.0f)
		{
			UE_LOG(LogFort, Log, TEXT("PLAYLIST: Garbage Collection is being left alone by both Hotfix and Playlist: %s, it remains at %f"), *Playlist->PlaylistName.ToString(), GCTimeBetweenPurgingCVar->GetFloat());
		}
		else
		{
			GCTimeBetweenPurgingCVar->Set(Playlist->GarbageCollectionFrequency, ECVF_SetByConsole);
			UE_LOG(LogFort, Log, TEXT("PLAYLIST: Garbage Collection is being overridden by Playlist: %s, and is setting it to %f"), *Playlist->PlaylistName.ToString(), Playlist->GarbageCollectionFrequency);
		}
	}
}

bool AFortGameModeAthena::IsGameReadyToSelectLoot() const
{
	return bPlaylistDataLoaded;
}

void AFortGameModeAthena::GetMutators(TArray<AFortAthenaMutator*>& OutMutators, bool bOnlyActive) const
{
	if (!MutatorListComponent)
	{
		return;
	}

	for (AFortGameplayMutator* GameplayMutator : MutatorListComponent->Mutators)
	{
		AFortAthenaMutator* AthenaMutator = Cast<AFortAthenaMutator>(GameplayMutator);
		if (AthenaMutator && (!bOnlyActive || AthenaMutator->bMutatorActive))
		{
			OutMutators.Add(AthenaMutator);
		}
	}
}

FString AFortGameModeAthena::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	FString ExtraOptions;
	if (GetWorld()->IsPlayInEditor() && NewPlayerController && NewPlayerController->IsA<AFortLiveSpectatorController>())
	{
		ExtraOptions = TEXT("?SpectatorOnly=1");
	}

	FString ErrorMessage = Super::InitNewPlayer(NewPlayerController, UniqueId, Options + ExtraOptions, Portal);

	if (ErrorMessage.Len() <= 1 && NewPlayerController && NewPlayerController->IsA<AFortSpectateAFriendController>())
	{
		if (!static_cast<AFortSpectateAFriendController*>(NewPlayerController)->InitializeFriendSpectate(Options))
		{
			ErrorMessage = FString::Printf(TEXT("Failed to find friend to spectate from travel options"));
		}
	}

	TArray<AFortAthenaMutator*> Mutators;
	GetMutators(Mutators, true);
	for (AFortAthenaMutator* Mutator : Mutators)
	{
		Mutator->NotifyPlayerInit(NewPlayerController);
	}

	return ErrorMessage;
}

bool AFortGameModeAthena::ShouldCreateTaggedActorsManager() const
{
	return false;
}
