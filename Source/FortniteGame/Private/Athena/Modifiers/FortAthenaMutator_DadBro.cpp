// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/Modifiers/FortAthenaMutator_DadBro.h"
#include "Net/UnrealNetwork.h"
#include "Athena/FortPlaylistAthena.h"
#include "FortKismetLibrary.h"
#include "FortTimeOfDayManagerInterface.h"

void AFortAthenaMutator_DadBro::ApplyTimeOfDayOverride()
{
	if (OverrideTimeOfDay.AsBool(GetSizeModeLevel()))
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(this);
		if (TimeOfDayManager)
		{
			TimeOfDayManager->SetTimeOfDay(OverriddenTimeOfDay.GetValueAtLevel(GetSizeModeLevel()));
			TimeOfDayManager->SetTimeOfDaySpeedFactor(OverriddenTimeOfDayRate.GetValueAtLevel(GetSizeModeLevel()));
		}
	}
}

float AFortAthenaMutator_DadBro::GetSizeModeLevel() const
{
	if (UseLevelsForSizeModes.AsBool())
	{
		if (CachedSizeModeLevel >= 0.0f)
		{
			return CachedSizeModeLevel;
		}

		float SizeModeLevel = 0.0f;
		if (const UFortPlaylistAthena* Playlist = UFortPlaylistAthena::GetCurrentPlaylist(GetWorld(), true))
		{
			switch (Playlist->MaxTeamSize)
			{
			case 1:
				break;
			case 2:
				CachedSizeModeLevel = 1.0f;
				return 1.0f;
			default:
				SizeModeLevel = 2.0f;
				break;
			}
		}

		CachedSizeModeLevel = SizeModeLevel;
		return SizeModeLevel;
	}

	return 0.0f;
}

EFortMutatorReturnValue AFortAthenaMutator_DadBro::GetTimeOfDayOverride(bool& bOutOverrideTimeOfDay, bool& bOutRandomTimeOfDay, float& OutTimeOfDay, float& OutTimeOfDaySpeed)
{
	if (!OverrideTimeOfDay.AsBool(GetSizeModeLevel()))
	{
		return EFortMutatorReturnValue::Ignore;
	}

	bOutOverrideTimeOfDay = true;
	bOutRandomTimeOfDay = false;
	OutTimeOfDay = OverriddenTimeOfDay.GetValueAtLevel(GetSizeModeLevel());
	OutTimeOfDaySpeed = OverriddenTimeOfDayRate.GetValueAtLevel(GetSizeModeLevel());
	return EFortMutatorReturnValue::OverrideReturn;
}

void AFortAthenaMutator_DadBro::DespawnPickupsForAoE(float InstantDespawnRange, float MaxDespawnRange, float DespawnTravelSpeed)
{
}

void AFortAthenaMutator_DadBro::DoDebugSphereForImpulse_Implementation()
{
}

FRotator AFortAthenaMutator_DadBro::GetDesiredDadBroRotation() const
{
	return FRotator();
}

float AFortAthenaMutator_DadBro::GetTimeSinceDadBroStart() const
{
	return float();
}

void AFortAthenaMutator_DadBro::HandleAIDied(UFortAIEncounterInfo* Encounter, AFortAIPawn* DyingEnemy)
{
}

void AFortAthenaMutator_DadBro::HandleAISpawned(UFortAIEncounterInfo* Encounter, AFortAIPawn* SpawnedEnemy)
{
}

void AFortAthenaMutator_DadBro::HandleNewTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface> NewTodManager) const
{
	if (OverrideTimeOfDay.AsBool(GetSizeModeLevel()))
	{
		if (IFortTimeOfDayManagerInterface* TimeOfDayManager = NewTodManager.GetInterface())
		{
			NewTodManager->SetTimeOfDay(OverriddenTimeOfDay.GetValueAtLevel(GetSizeModeLevel()));
			TimeOfDayManager->SetTimeOfDaySpeedFactor(OverriddenTimeOfDayRate.GetValueAtLevel(GetSizeModeLevel()));
		}
	}
}

void AFortAthenaMutator_DadBro::ListenedPawnLanded(const FHitResult& Hit)
{
}

void AFortAthenaMutator_DadBro::OnRep_DadBroCodeState()
{
}

void AFortAthenaMutator_DadBro::OnRep_DadBroPawn()
{
}

void AFortAthenaMutator_DadBro::ResetBackToStartSafeZone()
{
}

void AFortAthenaMutator_DadBro::StartNextSafeZonePhase()
{
}

void AFortAthenaMutator_DadBro::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortAthenaMutator_DadBro, DadBroPawn);
	DOREPLIFETIME(AFortAthenaMutator_DadBro, DadBroCodeState);
	DOREPLIFETIME(AFortAthenaMutator_DadBro, ServerTimeDadBroStarted);
	DOREPLIFETIME(AFortAthenaMutator_DadBro, TimeTakenToDefeatDadBro);
}
