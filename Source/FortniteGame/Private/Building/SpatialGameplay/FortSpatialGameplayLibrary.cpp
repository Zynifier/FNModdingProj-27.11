// Copyright Epic Games, Inc. All Rights Reserved.

#include "Building/SpatialGameplay/FortSpatialGameplayLibrary.h"
#include "Building/FortSpatialGameplayInterface.h"
#include "Building/FortVolume.h"
#include "Building/FortVolumeManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerState.h"
#include "GameplayVolume.h"
#include "Playspace.h"
#include "PlayspaceLibrary.h"

bool UFortSpatialGameplayLibrary::GetComponentsFromSpatialGameplayInterfaceByClass(const TScriptInterface<IFortSpatialGameplayInterface>& SpatialGameplayInterface, const TSubclassOf<UActorComponent> ComponentType, TArray<UActorComponent*>& OutComponents)
{
	return false;
}

FName UFortSpatialGameplayLibrary::GetSpatialGameplayInterfaceFNameForActor(const AActor* Actor)
{
	return FName();
}

IFortSpatialGameplayInterface* UFortSpatialGameplayLibrary::GetSpatialGameplayInterfaceForPlayerState(const APlayerState* PlayerState)
{
	if (!IsValid(PlayerState))
	{
		return nullptr;
	}

	UWorld* World = PlayerState->GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}

	AFortVolumeManager* VolumeManager = AFortVolumeManager::GetVolumeManagerForWorldContext(World);
	if (VolumeManager == nullptr)
	{
		return nullptr;
	}

	if (AFortVolume* Volume = VolumeManager->GetVolumeForPlayerState(PlayerState))
	{
		return Volume;
	}

	return nullptr;
}

IFortSpatialGameplayInterface* UFortSpatialGameplayLibrary::GetSpatialGameplayInterfaceForActorWithComponent(AActor* Actor, const TSubclassOf<UActorComponent>& ComponentClass)
{
	if (!IsValid(Actor))
	{
		return nullptr;
	}

	APlayspace* Playspace = nullptr;
	if (AGameplayVolume* GameplayVolume = Cast<AGameplayVolume>(Actor))
	{
		Playspace = GameplayVolume->GetPlayspace();
	}
	else
	{
		Playspace = UPlayspaceLibrary::GetPlayspaceForActor(Actor->GetWorld(), Actor);
	}

	return IFortSpatialGameplayInterface::FindSpatialGameplayInterface(Playspace, [&ComponentClass](IFortSpatialGameplayInterface* SpatialGameplayInterface)
	{
		return SpatialGameplayInterface->GetSpatialGameplayActor()->FindComponentByClass(ComponentClass) != nullptr;
	});
}

UActorComponent* UFortSpatialGameplayLibrary::GetComponentFromSpatialGameplayInterface(IFortSpatialGameplayInterface* SpatialGameplayInterface, const TSubclassOf<UActorComponent>& ComponentClass)
{
	if (SpatialGameplayInterface == nullptr)
	{
		return nullptr;
	}

	AActor* SpatialGameplayActor = SpatialGameplayInterface->GetSpatialGameplayActor();
	if (SpatialGameplayActor == nullptr)
	{
		return nullptr;
	}

	return SpatialGameplayActor->FindComponentByClass(ComponentClass);
}
