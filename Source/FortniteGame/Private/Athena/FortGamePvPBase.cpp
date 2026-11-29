// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/FortGamePvPBase.h"
#include "Athena/FortPlayerControllerAthena.h"
#include "UI/FortUIPvP.h"

AFortGamePvPBase::AFortGamePvPBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	NumTeams = 0;
	PlayerControllerClass = AFortPlayerControllerAthena::StaticClass();
	HUDClass = AFortUIPvP::StaticClass();
	GameModeSessionString = TEXT("FORTPVP");
	bCriticalMissionEligible = false;
	CurrentPlaylistId = 1;
	CurrentPlaylistName = NAME_None;
}

void AFortGamePvPBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (HasMatchEnded())
	{
		NewPlayer->GameHasEnded(nullptr, false);
	}
}
