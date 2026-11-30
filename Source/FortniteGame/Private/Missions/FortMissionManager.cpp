// Copyright Epic Games, Inc. All Rights Reserved.

#include "Missions/FortMissionManager.h"
#include "FortAssetManager.h"
#include "FortGameState.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "FortGameData.h"
#include "Internationalization/Text.h"
#include "Missions/FortMission.h"
#include "Missions/FortMissionCSVEventMap.h"
#include "Missions/FortMissionInfo.h"
#include "Missions/FortSpawnableByPlacementSystemInterface.h"
#include "Missions/MissionTypes.h"
#include "Net/UnrealNetwork.h"
#include "Player/FortPlayerController.h"

namespace
{
	FString MissionEventToString(const FFortMissionEvent& MissionEvent)
	{
		FString EventString;
		EventString.AppendChars(TEXT("\n****Mission EVENT****\n"), 23);
		EventString += FString::Printf(TEXT("EventType: %s,\n"), *MissionEvent.EventType.ToString());
		if (MissionEvent.EventFocus != nullptr)
		{
			EventString += FString::Printf(TEXT("EventFocus: %s,\n"), *MissionEvent.EventFocus->GetFName().ToString());
		}
		if (MissionEvent.EventContent != nullptr)
		{
			EventString += FString::Printf(TEXT("EventContent: %s,\n"), *MissionEvent.EventContent->GetFName().ToString());
		}
		if (MissionEvent.EventInstigator != nullptr)
		{
			EventString += FString::Printf(TEXT("EventInstigator: %s,\n"), *MissionEvent.EventInstigator->GetFName().ToString());
		}
		EventString += FString::Printf(TEXT("GenericInt: %d\n"), MissionEvent.GenericInt);
		EventString += FString::Printf(TEXT("GenericFloat: %f\n"), MissionEvent.GenericFloat);
		EventString += FString::Printf(TEXT("GenericText: %s\n"), *MissionEvent.GenericText.ToString());
		return EventString;
	}
}

bool AFortMissionManager::GetSpawnLocationActorsMatchingEntryItemQuery(UObject* WorldContextObject, const FGameplayTagQuery& TagQuery, TArray<AActor*>& SpawnLocationActors)
{
	return false;
}

bool AFortMissionManager::GetSpawnLocationActorsThatHaveAddedTagsMatchingQuery(UObject* WorldContextObject, const FGameplayTagQuery& TagQuery, TArray<AActor*>& SpawnLocationActors)
{
	return false;
}

void AFortMissionManager::MissionsUpdated()
{
}

void AFortMissionManager::OnRep_AllMissionEnemyClasses()
{
}

void AFortMissionManager::ExecuteMissionEvent(const FFortMissionEvent& MissionEvent)
{
	static const FName NewPlayerEventName(TEXT("NewPlayer"));
	static const FName PlayerExitEventName(TEXT("PlayerExit"));
	static const FName PlayerAbandonEventName(TEXT("PlayerAbandon"));

	if (MissionEvent.EventType == NewPlayerEventName || MissionEvent.EventType == PlayerExitEventName || MissionEvent.EventType == PlayerAbandonEventName)
	{
		UpdateMissionParticipants(MissionEvent);
	}

	for (int32 MissionIndex = 0; MissionIndex < Missions.Num(); ++MissionIndex)
	{
		AFortMission* Mission = Missions[MissionIndex];
		if (Mission != nullptr)
		{
			if (!MissionEvent.MissionGuid.IsValid() || Mission->GetMissionGuid() == MissionEvent.MissionGuid)
			{
				Mission->HandleMissionEvent(MissionEvent);
			}
		}
	}

	TArray<TWeakObjectPtr<UObject>> EventReceivers;
	GetMissionEventReceivers(EventReceivers, FGuid());
	DispatchToReceivers(MissionEvent, EventReceivers);

	if (!MissionEvent.MissionGuid.IsValid())
	{
		if (BluGloManager != nullptr)
		{
			AFortMission::SendMissionEventToObject(BluGloManager, MissionEvent);
		}
	}

	OnMissionEventExecuted.Broadcast(MissionEvent);

	FString CSVEventName(TEXT(""));
	UFortGameData* GameData = UFortAssetManager::Get().GetGameData();
	UFortMissionCSVEventMap* CSVEventMap = GameData->MissionCSVEventMap.LoadSynchronous();
	if (CSVEventMap != nullptr)
	{
		if (const FString* MappedCSVEventName = CSVEventMap->MissionMappings.Find(MissionEvent.EventType))
		{
			CSVEventName = *MappedCSVEventName;
			UE_LOG(LogFortMission, Log, TEXT("Firing CSVEvent %s for MissionEvent %s!"), *CSVEventName, *MissionEvent.EventType.ToString());
		}
	}

	UE_LOG(LogFortMission, VeryVerbose, TEXT("%s"), *MissionEventToString(MissionEvent));
}

void AFortMissionManager::UpdateMissionParticipants(const FFortMissionEvent& MissionEvent)
{
	static const FName NewPlayerEventName(TEXT("NewPlayer"));
	static const FName PlayerExitEventName(TEXT("PlayerExit"));
	static const FName PlayerAbandonEventName(TEXT("PlayerAbandon"));

	AFortPlayerController* PlayerController = nullptr;
	bool bIsExit = false;
	bool bIsAbandon = false;
	FUniqueNetIdRepl AbandoningPlayerId;

	if (MissionEvent.EventType == NewPlayerEventName)
	{
		UFortNewPlayerParams* NewPlayerParams = Cast<UFortNewPlayerParams>(MissionEvent.Params);
		if (NewPlayerParams != nullptr)
		{
			PlayerController = NewPlayerParams->NewPlayerController;
		}
	}
	else if (MissionEvent.EventType == PlayerAbandonEventName)
	{
		UFortPlayerAbandonParams* AbandonParams = Cast<UFortPlayerAbandonParams>(MissionEvent.Params);
		AbandoningPlayerId = AbandonParams->AbandoningPlayerId;
		bIsAbandon = true;
	}
	else if (MissionEvent.EventType == PlayerExitEventName)
	{
		UFortPlayerExitParams* ExitParams = Cast<UFortPlayerExitParams>(MissionEvent.Params);
		if (ExitParams != nullptr)
		{
			PlayerController = ExitParams->ExitingPlayerController;
		}
		bIsExit = true;
	}
	else
	{
		return;
	}

	if (bIsAbandon || PlayerController != nullptr)
	{
		for (int32 MissionIndex = 0; MissionIndex < Missions.Num(); ++MissionIndex)
		{
			AFortMission* Mission = Missions[MissionIndex];
			if (Mission != nullptr)
			{
				if (bIsAbandon)
				{
					Mission->RemoveParticipantAccount(AbandoningPlayerId);
				}
				else if (bIsExit)
				{
					if (Mission->IsPlayerParticipating(PlayerController))
					{
						Mission->MarkParticipantDisconnected(PlayerController);
					}
				}
				else if (Mission->BlueprintCanPlayerParticipate(PlayerController))
				{
					Mission->AddParticipantAccount(PlayerController);
				}
			}
		}
	}
}

void AFortMissionManager::GetMissionEventReceivers(TArray<TWeakObjectPtr<UObject>>& OutReceivers, const FGuid& ReceiversMissionGuid) const
{
	OutReceivers.Reset();
	if (const TArray<TWeakObjectPtr<UObject>>* FoundReceivers = MissionEventReceivers.Find(ReceiversMissionGuid))
	{
		OutReceivers = *FoundReceivers;
	}
}

void AFortMissionManager::OnRep_CurrentUIFocusedMission()
{
}

void AFortMissionManager::OnRep_EarnedBadgesArray()
{
}

void AFortMissionManager::OnRep_MissionUIActors()
{
}

bool AFortMissionManager::ShouldShowSecondaryMissionHeaders() const
{
	return false;
}

void AFortMissionManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortMissionManager, BluGloManager);
	DOREPLIFETIME(AFortMissionManager, AllMissionEnemyClasses);
	DOREPLIFETIME(AFortMissionManager, MissionUIActors);
	DOREPLIFETIME(AFortMissionManager, CurrentUIFocusedMission);
	DOREPLIFETIME(AFortMissionManager, MissionClosestToPar);
	DOREPLIFETIME(AFortMissionManager, EarnedBadgesArray);
}

void AFortMissionManager::DispatchToReceivers(const FFortMissionEvent& MissionEvent, TArray<TWeakObjectPtr<UObject>>& Receivers) const
{
	for (int32 ReceiverIndex = 0; ReceiverIndex < Receivers.Num(); ++ReceiverIndex)
	{
		UObject* Receiver = Receivers[ReceiverIndex].Get();
		if (Receiver != nullptr)
		{
			IFortSpawnableByPlacementSystemInterface* ReceiverInterface = Cast<IFortSpawnableByPlacementSystemInterface>(Receiver);
			if (!MissionEvent.MissionGuid.IsValid() || ReceiverInterface == nullptr || ReceiverInterface->GetMissionGuid() == MissionEvent.MissionGuid)
			{
				AFortMission::SendMissionEventToObject(Receiver, MissionEvent);
			}
		}
		else
		{
			Receivers.RemoveAtSwap(ReceiverIndex);
			--ReceiverIndex;
		}
	}
}

AFortMissionManager* AFortMissionManager::GetFortMissionManager(const UWorld* World)
{
	if (World == nullptr)
	{
		return nullptr;
	}

	AFortGameState* FortGameState = Cast<AFortGameState>(World->GetGameState());
	return FortGameState ? FortGameState->MissionManager : nullptr;
}

AFortMission* AFortMissionManager::GetPrimaryMission() const
{
	for (AFortMission* Mission : Missions)
	{
		if (Mission != nullptr && Mission->MissionInfo != nullptr && Mission->MissionInfo->MissionType == EFortMissionType::Primary)
		{
			return Mission;
		}
	}
	return nullptr;
}
