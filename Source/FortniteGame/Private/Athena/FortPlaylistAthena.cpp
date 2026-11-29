// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/FortPlaylistAthena.h"
#include "Athena/FortGameStateAthena.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Info.h"
#include "FortniteGame.h"

UFortPlaylistAthena* UFortPlaylistAthena::GetCurrentPlaylist(const UObject* WorldContextObject, bool bReturnDefaultIfNull)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	if (World != nullptr)
	{
		if (AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(World->GetGameState()))
		{
			if (UFortPlaylistAthena* Playlist = GameState->GetCurrentPlaylist())
			{
				return Playlist;
			}
		}
	}

	if (bReturnDefaultIfNull)
	{
		return GetMutableDefault<UFortPlaylistAthena>();
	}

	return nullptr;
}

UClass* UFortPlaylistAthena::GetDefaultCreativeTimeOfDayManagerClass() const
{
	UClass* TimeOfDayManagerClass = DefaultCreativeTOD.LoadSynchronous();
	if (TimeOfDayManagerClass != nullptr && TimeOfDayManagerClass->IsChildOf(AInfo::StaticClass()))
	{
		return TimeOfDayManagerClass;
	}

	UE_LOG(LogFort, Warning, TEXT("No Time Of Day manager class defined for use in creative playlist."));
	return nullptr;
}

void UFortPlaylistAthena::CreateCalendarPayload_Enabling()
{
}

void UFortPlaylistAthena::CreateCalendarPayload_RegionalOverride()
{
}

int32 UFortPlaylistAthena::GetLastTeamNumber(const UObject* InWorldContext, const UFortPlaylistAthena* InPlaylist)
{
	return int32();
}

int32 UFortPlaylistAthena::GetMaxNumberOfTeams(const UObject* InWorldContext, const UFortPlaylistAthena* InPlaylist)
{
	return int32();
}

int32 UFortPlaylistAthena::GetMaxPlayerCount(const UObject* InWorldContext, const UFortPlaylistAthena* InPlaylist)
{
	return int32();
}

int32 UFortPlaylistAthena::GetMaxTeamSize(const UObject* InWorldContext, const UFortPlaylistAthena* InPlaylist)
{
	return int32();
}
