// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Playspaces/Components/FortPlayspaceComponent.h"
#include "FortPlayspaceComponent_WorldTimeOfDayOverride.generated.h"

class ULevel;
class UFortProjectPlayComponent;

UCLASS(MinimalAPI, BlueprintType, Blueprintable, HideCategories=("Trigger", "PhysicsVolume"), meta=(BlueprintSpawnableComponent))
class UFortPlayspaceComponent_WorldTimeOfDayOverride : public UFortPlayspaceComponent
{
	GENERATED_BODY()

public:
	UFortPlayspaceComponent_WorldTimeOfDayOverride(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleLevelsLoaded(const FString& PackageName, const TArray<ULevel*>& Levels);

	void OverrideWorldTimeOfDay(ULevel* Level);

	TWeakObjectPtr<UFortProjectPlayComponent> ProjectPlayComponent;

};
