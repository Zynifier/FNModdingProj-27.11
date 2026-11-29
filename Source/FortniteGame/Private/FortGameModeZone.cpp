// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortGameModeZone.h"
#include "Building/FortBuildingOctreeManager.h"
#include "Components/GameFrameworkComponentManager.h"
#include "FortGameStateZone.h"
#include "Missions/FortTaggedActorsManager.h"
#include "Player/FortPlayerController.h"
#include "Missions/FortMissionManager.h"
#include "Player/FortPlayerControllerZone.h"
#include "Player/FortPlayerStateZone.h"

AFortGameModeZone::AFortGameModeZone(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GameStateClass = AFortGameStateZone::StaticClass();
	MissionManagerClass = AFortMissionManager::StaticClass();
	PlayerControllerClass = AFortPlayerControllerZone::StaticClass();
	PlayerStateClass = AFortPlayerStateZone::StaticClass();
	bSpawnAllStuff = false;
	bDisableAI = false;
	bInitBeaconAtInitGame = true;
	bStartPlayersAsSpectators = true;
	EndOfZoneRemainTime = 150;
	GameModeSessionString = TEXT("FORTPVE");
	bCriticalMissionEligible = true;
	bAllowEnemyAIWorldItemLootDrops = true;
	bAllowEnemyAIItemCacheLootDrops = true;
	bAllowContainerItemCacheLootDrops = true;
	SpectateAfterDeath_DelayFirst = FScalableFloat(5.0f);
	SpectateAfterDeath_DelayRepeating = 2.0f;
	bSupportOneHitBuildingActorRecycling = false;
	bOneHitResourcesGoToOwner = true;
	StormWindInactiveMagnitudeScalar = 1.0f;
	StormWindActiveMagnitudeScalar = 1.0f;
	LongRangeAutoPickupInterval = 0.5f;
	LongRangeAutoPickupRadius = 400.0f;
	FrameTimeWithoutSleepHistogramBucketsMs = { 0.0, 8.3333333333333339, 16.666666666666668, 33.333333333333336, 66.666666666666671, 100.0, 200.0 };
	GameNetDriverTickFlushCostPerClientBucketsMicroSec = { 0.0, 450.0, 750.0, 1000.0, 2000.0, 5000.0 };
	DemoNetDriverTickFlushTimeHistogramBucketsMs = { 0.0, 5.0, 10.0, 15.0, 30.0, 50.0 };
	CPUTimeBuckets = { 0.0, 18.0, 36.0, 75.0, 120.0, 250.0 };
	CPUPercentPerCoreBuckets = { 0.0, 25.0, 50.0, 75.0, 90.0, 100.0, 125.0, 150.0, 200.0 };
	ActorsStarvedByClassTimeHistogramBuckets = { 0.0, 34.0, 67.0, 100.0, 200.0, 300.0, 500.0, 1000.0, 2000.0, 5000.0 };
}

void AFortGameModeZone::ClearPlayerStartLocationOverrides()
{
}

AFortPlayerStartupController* AFortGameModeZone::GetPlayerStartupController()
{
	return nullptr;
}

TSubclassOf<UGameplayEffect> AFortGameModeZone::GetTeammateReviveGameplayEffectOverride_Implementation()
{
	return TSubclassOf<UGameplayEffect>();
}

bool AFortGameModeZone::IsGameReadyToSelectLoot() const
{
	return false;
}

bool AFortGameModeZone::IsSpectatingAllowedAfterDeath_Implementation() const
{
	return false;
}

void AFortGameModeZone::OnEveningReached()
{
}

void AFortGameModeZone::OnMorningReached()
{
}

void AFortGameModeZone::ReplicateHealthAndShield()
{
}

void AFortGameModeZone::SetActiveSpawnPad(ABuildingSMActor* InActiveSpawnPad)
{
}

void AFortGameModeZone::SetEnemyAIItemCacheLootDrops(bool bValue)
{
}

void AFortGameModeZone::SetJoinability(bool bMatchJoinable)
{
}

void AFortGameModeZone::SetPlayerStartLocationOverrides(TArray<FVector> InPlayerStarts, AFortMission* InMission)
{
}

void AFortGameModeZone::SetSpawnWithinStormShield(bool bSpawnInStormShield)
{
}

void AFortGameModeZone::SetZoneLootNamedWeightsMapOverride(const TMap<FName, float>& NewOverrideMap)
{
}

void AFortGameModeZone::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	if (ShouldCreateTaggedActorsManager())
	{
		TaggedActorsManager = NewObject<UFortTaggedActorsManager>(this);
	}

	BuildingOctreeManager = NewObject<UFortBuildingOctreeManager>(this);
}

void AFortGameModeZone::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	AFortPlayerController* FortPlayerController = Cast<AFortPlayerController>(NewPlayer);
	if (bWorldIsReady)
	{
		AActor* StartSpot = ChoosePlayerStart(FortPlayerController);
		FortPlayerController->AssignInitialStartSpot(StartSpot);
	}
}

void AFortGameModeZone::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (OnPlayerLogin.IsBound())
	{
		OnPlayerLogin.Broadcast(NewPlayer);
	}
}

bool AFortGameModeZone::ShouldCreateTaggedActorsManager() const
{
	return true;
}
