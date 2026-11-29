// Copyright Epic Games, Inc. All Rights Reserved.

#include "AI/FortAIDirector.h"
#include "AI/FortAIController.h"
#include "AI/FortAIEncounterInfo.h"
#include "Engine/World.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortniteGame.h"
#include "Pawns/FortAIPawn.h"
#include "VisualLogger/VisualLogger.h"

void AFortAIDirector::Activate()
{
}

TArray<TEnumAsByte<EFortEncounterDirection::Type>> AFortAIDirector::ConvertInvalidDirectionsToValidDirections(TArray<TEnumAsByte<EFortEncounterDirection::Type>> InvalidDirections)
{
	return TArray<TEnumAsByte<EFortEncounterDirection::Type>>();
}

void AFortAIDirector::Deactivate()
{
}

void AFortAIDirector::GetAmbientThreatEncounterSpawnLocations(TArray<FVector>& AmbientThreatEncounterSpawnLocations) const
{
}

EFortEncounterDirection::Type AFortAIDirector::GetEncounterDirectionFromVector(FVector DirectionVector)
{
	return EFortEncounterDirection::Type();
}

int32 AFortAIDirector::GetNumActiveEncounters()
{
	return int32();
}

int32 AFortAIDirector::GetNumPlayers() const
{
	return int32();
}

int32 AFortAIDirector::GetPlayerPawnsInRange(const FVector& Origin, const float Radius, TArray<AFortPlayerPawn*>& OutPawns) const
{
	return int32();
}

TArray<ABuildingRift*> AFortAIDirector::GetRiftsFromClosestActiveEncounterTo(AActor* Target) const
{
	return TArray<ABuildingRift*>();
}

FVector AFortAIDirector::GetVectorFromEncounterDirection(EFortEncounterDirection::Type Direction)
{
	return FVector();
}

bool AFortAIDirector::IsAnyActiveEncounterRelevantToDefender(AFortAIPawn* Defender) const
{
	return false;
}

bool AFortAIDirector::IsAnyActiveEncounterRelevantToPlayer(const AFortPlayerPawn* Player) const
{
	return false;
}

bool AFortAIDirector::IsAnyAIRelevantToPlayer(AFortPlayerPawn* Player) const
{
	return false;
}

bool AFortAIDirector::IsAnyEncounterGoalWithinDistanceOfPoint(const FVector& Point, float Distance, bool bOnlyActiveEncounters) const
{
	return false;
}

bool AFortAIDirector::IsLineTooCloseToPatrolWards(const FVector& LineStart, const FVector& LineEnd) const
{
	return false;
}

bool AFortAIDirector::IsPointTooCloseToPatrolWards(const FVector& Point, const EWardAffectType WardEffectTypeFilter) const
{
	return false;
}

void AFortAIDirector::OnDayPhaseChanged(EFortDayPhase CurrentDayPhase, EFortDayPhase PreviousDayPhase, bool bAtCreation)
{
	UE_VLOG(this, LogFortAIDirector, Verbose, TEXT("OnDayPhaseChanged: %s."), *IFortTimeOfDayManagerInterface::GetNameOfPhase(CurrentDayPhase));

	if (CurrentDayPhase == EFortDayPhase::Night)
	{
		Activate();

		for (FConstControllerIterator It = GetWorld()->GetControllerIterator(); It; ++It)
		{
			AFortAIController* AIController = Cast<AFortAIController>(It->Get());
			if (AIController && AIController->MyFortPawn)
			{
				AIController->NotifyNightFall();
			}
		}

		UE_VLOG(this, LogFortAIDirector, Verbose, TEXT("Night!  Director Activated, AI notified of night fall."));
	}
	else
	{
		Deactivate();

		if (CurrentDayPhase == EFortDayPhase::Morning)
		{
			for (FConstControllerIterator It = GetWorld()->GetControllerIterator(); It; ++It)
			{
				AFortAIController* AIController = Cast<AFortAIController>(It->Get());
				if (AIController && AIController->MyFortPawn)
				{
					if (AIController->MyFortPawn->AIType != EFortressAIType::FAT_Dormant)
					{
						if (AIController->MyFortPawn->AIType == EFortressAIType::FAT_Encounter && AIController->MyFortPawn->EncounterInfo == nullptr)
						{
							AIController->MyFortPawn->DelayedSuicide(1.5f);
						}
					}
					else
					{
						AIController->NotifyMorning();
					}
				}
			}

			for (int32 EncounterIndex = 0; EncounterIndex < ActiveEncounters.Num(); ++EncounterIndex)
			{
				UFortAIEncounterInfo* Encounter = ActiveEncounters[EncounterIndex];
				if (Encounter && Encounter->MyAIDirector && Encounter->bNukeWavesAtDaybreak)
				{
					Encounter->NukeWaves();
				}
			}

			UE_VLOG(this, LogFortAIDirector, Verbose, TEXT("OnDayPhaseChanged(): Director Deactivated, AI spawned as dormant notified of morning, and other AI delayed suicide."));
		}
	}

	PostDayPhaseChanged(CurrentDayPhase, PreviousDayPhase, bAtCreation);
}

void AFortAIDirector::RegisterPatrolWard(TScriptInterface<IFortPatrolWardInterface> PatrolWard)
{
}

UFortAIEncounterInfo* AFortAIDirector::StartEncounter(FString& EncounterInstigator, UFortDifficultyEncounterSettings* DifficultyEncounterSettings, FFortAIEncounterQueryData OptionalQueryData)
{
	return nullptr;
}

void AFortAIDirector::UnregisterPatrolWard(TScriptInterface<IFortPatrolWardInterface> PatrolWard)
{
}
