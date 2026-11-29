// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/GameStateComponent.h"
#include "FortGameStateComponent.generated.h"

class AActor;
class AController;
class AFortPlayerState;
class AFortPlayerStateAthena;
class APlayerController;

UCLASS(MinimalAPI, HideCategories=("Trigger", "PhysicsVolume"))
class UFortGameStateComponent : public UGameStateComponent
{
	GENERATED_BODY()

public:
	FORTNITEGAME_API UFortGameStateComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual bool IsRespawningAllowed(AFortPlayerState* PlayerState) const { return true; }
	virtual AActor* ChoosePlayerStart(AController* Player) { return nullptr; }
	virtual bool PlayerCanRestart(APlayerController* Player) { return true; }
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) {}
	virtual void InitializeAbandonMatchStateForPlayer(AFortPlayerStateAthena* PlayerState) {}

};

