// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortGameMode.h"
#include "FortGameState.h"
#include "Components/GameFrameworkComponentManager.h"
#include "FortTeamInfo.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Missions/FortMissionManager.h"
#include "Online/FortGameSession.h"
#include "Online/FortGameSessionDedicated.h"
#include "Player/FortPlayerController.h"
#include "Player/FortPlayerState.h"
#include "Replay/FortReplaySpectator.h"
#include "Replay/FortReplaySpectatorPawnBase.h"
#include "UI/FortUIZone.h"

AFortGameMode::AFortGameMode(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static const TSoftObjectPtr<UFortGameDeathPenalty> DBNODeathPenalty{ FSoftObjectPath(TEXT("/Game/DeathPenalty/DBNODeathPenalty")) };
	DefaultDeathPenaltyData = DBNODeathPenalty;

	PlayerControllerClass = AFortPlayerController::StaticClass();
	PlayerStateClass = AFortPlayerState::StaticClass();
	HUDClass = AFortUIZone::StaticClass();
	GameStateClass = AFortGameState::StaticClass();
	TeamInfoClass = AFortTeamInfo::StaticClass();
	MissionManagerClass = AFortMissionManager::StaticClass();
	bIsAutomatedTest = false;
	ZoneIndex = -1;
	TheaterSlot = -1;
	bUseSeamlessTravel = true;
	bOverrideRotationOnRestartPlayer = true;
	PendingTimerState = EFortGameplayState::Invalid;
	CurrentPlaylistId = -1;
	ReplaySpectatorPlayerControllerClass = AFortReplaySpectator::StaticClass();
	SpectatorClass = AFortReplaySpectatorPawnBase::StaticClass();
	GameplayServerHitchThreshold = 0.08f;
	MovementTimeDiscrepancyHitchCooldown = 5.0f;
	AbilityRefireHitchCooldown = 2.0f;
	bCheckWeaponTracesForPlayerBuiltWalls = true;
	ConstructionTimeSeconds = FPlatformTime::Seconds();
	bEnableNotifications = true;
	bEnableReplicationGraph = false;
	bAlwaysFlushMMREndZoneEvents = true;
}

TSubclassOf<AGameSession> AFortGameMode::GetGameSessionClass() const
{
	if (IsRunningDedicatedServer())
	{
		return AFortGameSessionDedicated::StaticClass();
	}

	return AFortGameSession::StaticClass();
}

bool AFortGameMode::IsDBNOEnabled() const
{
	return bDBNOEnabled;
}

bool AFortGameMode::IsWorldReady() const
{
	return bWorldIsReady;
}

int32 AFortGameMode::GetTheaterSlot() const
{
	return TheaterSlot;
}

TSubclassOf<AInfo> AFortGameMode::GetTimeOfDayManagerClass() const
{
	return nullptr;
}

const FGameplayTagContainer& AFortGameMode::GetGameContextTags() const
{
	return GameContextTags;
}

void AFortGameMode::DumpReservations() const
{
	if (FortGameSession)
	{
		FortGameSession->DumpReservations();
	}
}

void AFortGameMode::OnEndOfDay()
{
}

void AFortGameMode::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	UGameFrameworkComponentManager::AddGameFrameworkComponentReceiver(this);
}

void AFortGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	AFortPlayerController* FortPlayerController = Cast<AFortPlayerController>(NewPlayer);
	if (bWorldIsReady)
	{
		AActor* StartSpot = ChoosePlayerStart(FortPlayerController);
		FortPlayerController->AssignInitialStartSpot(StartSpot);
	}
}

bool AFortGameMode::ShouldSpawnAtStartSpot(AController* Player)
{
	AFortPlayerController* FortPlayerController = Cast<AFortPlayerController>(Player);
	return FortPlayerController
		&& FortPlayerController->bAssignedStartSpawn
		&& !FortPlayerController->bHasInitiallySpawned
		&& FortPlayerController->StartSpot.IsValid();
}

FString AFortGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	return Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
}

bool AFortGameMode::ReadyToStartMatch_Implementation()
{
	if (!bWorldIsReady || IsMatchInProgress())
	{
		return false;
	}

	AFortGameState* FortGameState = Cast<AFortGameState>(GetWorld()->GetGameState());
	if (!FortGameState || !FortGameState->WorldManager)
	{
		return true;
	}

	if (NumPlayers <= 0)
	{
		const TConsoleVariableData<int32>* UseMissionBotsCVar = IConsoleManager::Get().FindTConsoleVariableDataInt(TEXT("ai.debug.UseMissionBots"));
		return UseMissionBotsCVar && UseMissionBotsCVar->GetValueOnGameThread() > 0;
	}

	bool bAnyPlayerReady = false;
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		AFortPlayerController* FortPlayerController = Cast<AFortPlayerController>(Iterator->Get());
		if (FortPlayerController && FortPlayerController->bReadyToStartMatch)
		{
			bAnyPlayerReady = true;
		}
	}

	return bAnyPlayerReady;
}
