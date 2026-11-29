// Copyright Epic Games, Inc. All Rights Reserved.

#include "Playspaces/Components/FortPlayspaceComponent_WorldTimeOfDayOverride.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "UObject/Package.h"
#include "Playspace.h"
#include "Components/FortProjectPlayComponent.h"
#include "FortWorldSettings.h"
#include "GameFramework/Info.h"

static bool bFortPlayspaceWorldTimeOfDayOverride = true;
static FAutoConsoleVariableRef CVarFortPlayspaceWorldTimeOfDayOverride(
	TEXT("FortPlayspace.WorldTimeOfDayOverride"),
	bFortPlayspaceWorldTimeOfDayOverride,
	TEXT("Whether or not to override the World Time of Day from the loaded FortProjectPlayComponent default map "),
	ECVF_Default);

UFortPlayspaceComponent_WorldTimeOfDayOverride::UFortPlayspaceComponent_WorldTimeOfDayOverride(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(false);
	bAutoRegister = true;
	bAutoActivate = true;
	bSubscribeToMeshNetwork = false;
}

void UFortPlayspaceComponent_WorldTimeOfDayOverride::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		if (APlayspace* Playspace = Cast<APlayspace>(GetOwner()))
		{
			ProjectPlayComponent = Playspace->FindComponentByClass<UFortProjectPlayComponent>();
		}

		if (UFortProjectPlayComponent* ProjectPlay = ProjectPlayComponent.Get())
		{
			ProjectPlay->OnProjectLevelsLoaded.AddUObject(this, &UFortPlayspaceComponent_WorldTimeOfDayOverride::HandleLevelsLoaded);
		}
	}
}

void UFortPlayspaceComponent_WorldTimeOfDayOverride::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HasAuthority())
	{
		if (UFortProjectPlayComponent* ProjectPlay = ProjectPlayComponent.Get())
		{
			ProjectPlay->OnProjectLevelsLoaded.RemoveAll(this);
		}
	}
}

void UFortPlayspaceComponent_WorldTimeOfDayOverride::HandleLevelsLoaded(const FString& PackageName, const TArray<ULevel*>& Levels)
{
	for (ULevel* Level : Levels)
	{
		if (Level && Level->GetPackage()->GetLoadedPath().GetPackageName() == PackageName)
		{
			OverrideWorldTimeOfDay(Level);
		}
	}
}

void UFortPlayspaceComponent_WorldTimeOfDayOverride::OverrideWorldTimeOfDay(ULevel* Level)
{
	if (!bFortPlayspaceWorldTimeOfDayOverride || !HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return;
	}

	AFortWorldSettings* WorldSettings = Cast<AFortWorldSettings>(World->GetWorldSettings(false, true));
	if (WorldSettings == nullptr)
	{
		return;
	}

	AFortWorldSettings* LevelWorldSettings = Cast<AFortWorldSettings>(Level->GetWorldSettings());
	if (LevelWorldSettings == nullptr)
	{
		return;
	}

	const TSubclassOf<AInfo> LevelTimeOfDayManagerClass = LevelWorldSettings->GetWorldTimeOfDayManagerClass();
	if (LevelTimeOfDayManagerClass)
	{
		WorldSettings->WorldTimeOfDayManager = LevelTimeOfDayManagerClass;
	}

	WorldSettings->WorldTimeOfDayManagerRotationZ = LevelWorldSettings->WorldTimeOfDayManagerRotationZ;
	WorldSettings->DisableAllTimeOfDayManagers(LevelWorldSettings->bDisableAllTimeOfDayManagers);
	WorldSettings->RespawnTimeOfDayManager();
}
