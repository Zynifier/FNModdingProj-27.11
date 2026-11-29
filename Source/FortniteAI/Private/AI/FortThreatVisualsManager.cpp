// Copyright Epic Games, Inc. All Rights Reserved.

#include "AI/FortThreatVisualsManager.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "FortGameStateZone.h"

AFortThreatVisualsManager* AFortThreatVisualsManager::GetThreatVisualsManager(const UObject* WorldContextObject)
{
	AFortGameStateZone* GameStateZone = Cast<AFortGameStateZone>(UGameplayStatics::GetGameState(WorldContextObject));
	if (!GameStateZone)
	{
		return nullptr;
	}

	return GameStateZone->ThreatVisualsManager;
}

void AFortThreatVisualsManager::BeginThreatVisualsPrecursor_Implementation(AActor* SourceActor, FVector ThreatLocation)
{
}

bool AFortThreatVisualsManager::GetCloudsAreHidden() const
{
	return false;
}

AThreatCloud* AFortThreatVisualsManager::GetThreatCloud(const FThreatLocationInfo& ThreatLocInfo) const
{
	return nullptr;
}

const TArray<FThreatLocationInfo> AFortThreatVisualsManager::GetThreatClouds() const
{
	return ThreatLocations.Locations;
}

void AFortThreatVisualsManager::OnRep_GoalActorLocations()
{
}

void AFortThreatVisualsManager::OnRep_HideClouds()
{
}

void AFortThreatVisualsManager::OnRep_StormWinds()
{
}

void AFortThreatVisualsManager::OnRep_ThreatLocations()
{
}

void AFortThreatVisualsManager::ResetMinimumCloudAltitude()
{
}

void AFortThreatVisualsManager::SetCloudsAreHidden(bool bHide)
{
}

void AFortThreatVisualsManager::SetMinimumCloudAltitude(float NewMinimumAltitude)
{
}

bool AFortThreatVisualsManager::StormsExist() const
{
	return ThreatLocations.Locations.Num() > 0;
}

void AFortThreatVisualsManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortThreatVisualsManager, bHideClouds);
	DOREPLIFETIME(AFortThreatVisualsManager, ThreatLocations);
	DOREPLIFETIME(AFortThreatVisualsManager, StormWindArray);
	DOREPLIFETIME(AFortThreatVisualsManager, GoalActorLocations);
}
