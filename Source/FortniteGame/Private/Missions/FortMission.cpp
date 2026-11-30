// Copyright Epic Games, Inc. All Rights Reserved.

#include "Missions/FortMission.h"
#include "Announcement/FortClientAnnouncement.h"
#include "Net/UnrealNetwork.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "FortGameStateZone.h"
#include "FortKismetLibrary.h"
#include "GameFramework/GameStateBase.h"
#include "Missions/FortMissionInfo.h"
#include "TimerManager.h"
#include "Missions/FortMissionManager.h"
#include "Objectives/FortObjectiveBase.h"
#include "GameFramework/OnlineReplStructs.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Player/FortPlayerController.h"

DEFINE_LOG_CATEGORY(LogFortMission);

namespace
{
	struct FHandleMissionEventParams
	{
		FGuid MissionGuid;
		FGameplayTagContainer ObjectiveHandle;
		UFortMissionEventParams* Params;
		UObject* EventFocus;
		UDataAsset* EventContent;
		AActor* EventInstigator;
		int32 GenericInt;
		float GenericFloat;
		FText GenericText;
		FGameplayTagContainer GameplayTags;
		FFortMissionEvent MissionEvent;
	};

	FUniqueNetIdRepl GetControllerUniqueNetId(const APlayerController* PlayerController)
	{
		if (const ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(PlayerController->Player))
		{
			return LocalPlayer->GetPreferredUniqueNetId();
		}

		if (PlayerController->PlayerState != nullptr)
		{
			return PlayerController->PlayerState->GetUniqueId();
		}

		return FUniqueNetIdRepl();
	}
}

void AFortMission::AddCompletionTag(FGameplayTag NewCompletionTag)
{
}

void AFortMission::AddCompletionTags(FGameplayTagContainer NewCompletionTagContainer)
{
}

void AFortMission::AddGoalsToAssignment(UFortAIAssignment* Assignment, const TArray<FFortAIGoalInfo>& GoalInfos)
{
}

void AFortMission::AddGoalsToEncounterAssignment(FFortAIAssignmentIdentifier AssignmentIdentifier, UFortAIEncounterInfo* const& Encounter, const TArray<FFortAIGoalInfo>& GoalInfos)
{
}

void AFortMission::AddGoalToAssignment(UFortAIAssignment* Assignment, const FFortAIGoalInfo& GoalInfo)
{
}

void AFortMission::AddGoalToEncounterAssignment(FFortAIAssignmentIdentifier AssignmentIdentifier, UFortAIEncounterInfo* const& Encounter, const FFortAIGoalInfo& GoalInfo)
{
}

void AFortMission::AddOrRemoveTimerTime_Implementation(float TimeToAdd)
{
}

bool AFortMission::AddParticipantAccount(AFortPlayerController* PlayerController)
{
	if (PlayerController == nullptr)
	{
		return false;
	}

	const FUniqueNetIdRepl ParticipantId = GetControllerUniqueNetId(PlayerController);
	ParticipatingButDisconnectedAccounts.Remove(ParticipantId);
	ParticipatingAccounts.AddUnique(ParticipantId);
	return true;
}

bool AFortMission::MarkParticipantDisconnected(AFortPlayerController* PlayerController)
{
	if (PlayerController == nullptr)
	{
		return false;
	}

	const FUniqueNetIdRepl ParticipantId = GetControllerUniqueNetId(PlayerController);
	const bool bRemoved = ParticipatingAccounts.Remove(ParticipantId) > 0;
	if (bRemoved)
	{
		ParticipatingButDisconnectedAccounts.AddUnique(ParticipantId);
	}
	return bRemoved;
}

void AFortMission::ApplyTieredModifierSet(const TArray<FTieredModifierSetData>& ModifierSetData, int32 Tier, int32 WaveNum, bool bDeferTemporaryModifiers, TArray<FActiveGameplayModifierHandle>& OutAppliedModifiers)
{
}

void AFortMission::AttemptMissionSave(const FString& OptionalSaveName)
{
}

bool AFortMission::BlueprintCanPlayerParticipate_Implementation(AFortPlayerController* PlayerController) const
{
	return false;
}

FFortMissionWeightedReward AFortMission::ChooseRandomReward()
{
	return FFortMissionWeightedReward();
}

EAssignmentCreationResult AFortMission::CreateEncounterAssignment(const FGameplayTagContainer& AssignmentTags, UFortAIEncounterInfo* const& Encounter, UFortAIAssignmentSettings* AssignmentSettings, TSubclassOf<UFortAIGoalProvider> GoalProvider, FFortAIAssignmentIdentifier& AssignmentIdentifier)
{
	return EAssignmentCreationResult();
}

UFortAIEncounterSequence* AFortMission::CreateEncounterSequence(const FGameplayTagContainer& SequenceTags)
{
	return nullptr;
}

UFortAIEncounterSequence* AFortMission::CreateEncounterSequenceByIndex(int32 EncounterSequenceIndex)
{
	return nullptr;
}

void AFortMission::FindGoalLocationsForEncounterAssignment(const FFortAIAssignmentIdentifier& AssignmentIdentifier, UFortAIEncounterInfo* const& Encounter, TArray<FVector>& OutGoalLocations)
{
}

void AFortMission::FocusThisMission(FText FocusDisplayText, float FocusPercentage)
{
}

bool AFortMission::GetActorsSpawnedMatchingQuery(const FGameplayTagQuery& TagQuery, TArray<AActor*>& SpawnedActors) const
{
	return false;
}

TArray<AFortObjectiveBase*> AFortMission::GetAllObjectives() const
{
	return TArray<AFortObjectiveBase*>();
}

TSubclassOf<AFortClientAnnouncement_Basic> AFortMission::GetAnnouncementClassOverride() const
{
	return AnnouncementClassOverride;
}

FAvailableTierLayout AFortMission::GetAvailableTiers(UFortTieredCollectionLayout* TieredCollectionLayout, int32 MaxTierUnlocked)
{
	return FAvailableTierLayout();
}

int32 AFortMission::GetBuildingDamageLootTier(AFortPlayerController* PlayerController) const
{
	return int32();
}

UFortMissionConfigData* AFortMission::GetConfigData(FGameplayTagContainer InContainer)
{
	return nullptr;
}

int32 AFortMission::GetCurrentBluGloRewards_Implementation() const
{
	return int32();
}

FText AFortMission::GetCurrentFocusDisplayText() const
{
	return FText();
}

float AFortMission::GetCurrentFocusPercentage() const
{
	return float();
}

int32 AFortMission::GetDaysRemainingBeforeOverPar() const
{
	if (MissionInfo == nullptr)
	{
		return -1;
	}

	if (MissionInfo->UnderParBadge == nullptr || MissionInfo->ParTime <= 0)
	{
		return -1;
	}

	const int32 ParTimeDays = GetParTime();
	const int32 Remaining = ParTimeDays - GetDaysElapsed();
	return Remaining > 0 ? Remaining : 0;
}

int32 AFortMission::GetParTime() const
{
	if (MissionInfo == nullptr)
	{
		return -1;
	}

	return MissionInfo->ParTime;
}

int32 AFortMission::GetDaysElapsed() const
{
	if (MissionInfo == nullptr)
	{
		return -1;
	}

	if (MissionInfo->UnderParBadge == nullptr || MissionInfo->ParTime <= 0)
	{
		return -1;
	}

	AFortGameStateZone* GameStateZone = Cast<AFortGameStateZone>(GetWorld()->GetGameState());
	if (GameStateZone == nullptr)
	{
		return -1;
	}

	const int32 WorldDays = GameStateZone->GetWorldDaysElapsed();
	if (WorldDays < 0 || StartingDay < 0)
	{
		return -1;
	}

	const int32 DaysElapsed = WorldDays - StartingDay;
	return DaysElapsed > 0 ? DaysElapsed : 0;
}

float AFortMission::GetExpectedCompletionTime_Implementation() const
{
	return float();
}

FText AFortMission::GetMissionCompletionResultText_Implementation(EFortCompletionResult Result)
{
	return FText();
}

FGuid AFortMission::GetMissionGuid() const
{
	return FGuid();
}

FText AFortMission::GetMissionName() const
{
	return FText();
}

AFortObjectiveBase* AFortMission::GetObjectiveByHandle(const FGameplayTagContainer& ObjectiveHandle) const
{
	return nullptr;
}

TArray<FGameplayTagContainer> AFortMission::GetObjectiveHandlesWithTag(FGameplayTag ObjectiveTag, int32 MaxNumberOfObjectives) const
{
	return TArray<FGameplayTagContainer>();
}

EFortObjectiveStatus AFortMission::GetObjectiveStatusByHandle(const FGameplayTagContainer& ObjectiveHandle) const
{
	return EFortObjectiveStatus();
}

TArray<AFortPlayerController*> AFortMission::GetParticipatingMissionControllers() const
{
	return TArray<AFortPlayerController*>();
}

int32 AFortMission::GetPawnDamageLootTier(AFortPlayerController* PlayerController) const
{
	return int32();
}

FText AFortMission::GetRespawnTextOverride_Implementation() const
{
	return FText();
}

void AFortMission::GetRewardItemsByTag(const FGameplayTag RewardTag, TArray<UFortWorldItemDefinition*>& OutRewardItems)
{
}

void AFortMission::GetSpawningDistanceMinMaxOverrideForAIEncounter_Implementation(const UFortAIEncounterInfo* Encounter, float& OutSpawningDistanceMin, float& OutSpawningDistanceMax) const
{
}

bool AFortMission::GetSpawnLocationActorsMatchingQuery(const FGameplayTagQuery& TagQuery, TArray<AActor*>& SpawnLocationActors) const
{
	return false;
}

bool AFortMission::GetSpawnLocationsMatchingQuery(const FGameplayTagQuery& TagQuery, TArray<FVector>& SpawnLocations) const
{
	return false;
}

void AFortMission::GetTieredModifierSet(FName TieredModifierSetName, TArray<FTieredModifierSetData>& OutModifierSetData)
{
}

bool AFortMission::GetTierOutputForSelectedTier(int32 Tier, const UFortTieredCollectionLayout* TieredCollectionLayout, FFortTierCollectionLayoutOutput& Output) const
{
	return false;
}

bool AFortMission::GetValidTierCollectionLayoutOutputs(UFortTieredCollectionLayout* TieredCollectionLayout, int32 MaxTierUnlocked, TArray<FFortTierCollectionLayoutOutput>& OutTiers, TArray<FFortTierCollectionLayoutOutput>& OutLockedTiers)
{
	return false;
}

void AFortMission::GrantRewardsByTag(const FGameplayTag RewardTag, EFortRewardType::Type RewardType)
{
}

void AFortMission::HandleEncounterEnemyAISpawned(UFortAIEncounterInfo* Encounter, AFortAIPawn* SpawnedEnemy)
{
}

bool AFortMission::HasMissionPar() const
{
	return false;
}

bool AFortMission::HasSuccessfullyInitializedActorsForMission() const
{
	return false;
}

bool AFortMission::InitializeActorsForMission(AFortMission* Mission, TArray<AActor*>& OutActorsInitialized)
{
	return false;
}

bool AFortMission::InitializeActorsForMissionMatchingItemIdentifyingQuery(AFortMission* Mission, const FGameplayTagQuery& TagQuery, TArray<AActor*>& OutActorsInitialized)
{
	return false;
}

void AFortMission::InitializeModifiersRRV(int32 Seed)
{
}

bool AFortMission::IsPlayerParticipating(AFortPlayerController* PlayerController) const
{
	return false;
}

void AFortMission::LoadMissionsManually(TArray<FGuid>& OutAddedMissionGuids, TArray<UFortMissionInfo*>& MissionsToLoad)
{
}

void AFortMission::LoadPossibleMissionsManually(TArray<FGuid>& OutAddedMissionGuids, TArray<FFortPossibleMission>& PossibleMissionsToLoad)
{
}

void AFortMission::MissionTimerSet_Implementation()
{
}

void AFortMission::OnRep_ActiveObjectives()
{
}

void AFortMission::OnRep_bIsMissionVisible()
{
}

void AFortMission::OnRep_CurrentFocusDisplayData()
{
}

void AFortMission::OnRep_MissionInfo()
{
}

void AFortMission::OnRep_MissionStatus()
{
}

void AFortMission::OnRep_PotentialBadgesArray()
{
}

void AFortMission::OnRep_QuestOwnerAccount()
{
}

void AFortMission::OnRep_UIIndex()
{
}

void AFortMission::OnWaveCompleted(int32 Tier, int32 Wave, EFortCompletionResult Result)
{
}

void AFortMission::ProvideAllPotentialBadges(const TArray<FGameplayTag>& BadgeTags)
{
}

void AFortMission::RecordResourceActorSpawn(AActor* SpawnedActor)
{
}

void AFortMission::RegisterForBuildingHarvestedByPlayerEvent(FOnMissionBuildingSMActorHarvestedEvent Delegate, const FGameplayTagQuery& HarvestedBuildingRequirements)
{
}

void AFortMission::RegisterForContainerSearchedEvent(FOnMissionContainerSearchedEvent Delegate, const FGameplayTagQuery& ContainerRequirements)
{
}

void AFortMission::RemoveGoalFromEncounterAssignment(FFortAIAssignmentIdentifier AssignmentIdentifier, UFortAIEncounterInfo* const& Encounter, const FFortAIGoalInfo& GoalInfo)
{
}

void AFortMission::RemoveGoalsFromEncounterAssignment(FFortAIAssignmentIdentifier AssignmentIdentifier, UFortAIEncounterInfo* const& Encounter, const TArray<FFortAIGoalInfo>& GoalInfos)
{
}

bool AFortMission::RemoveParticipantAccount(FUniqueNetIdRepl& AbandoningPlayerId)
{
	return false;
}

bool AFortMission::RestartAllPlayers()
{
	return false;
}

void AFortMission::SendBotLogicMessage(const FString& EventName)
{
}

void AFortMission::SetMissionGameDifficulty(float GameDifficultyValue)
{
}

void AFortMission::SetRespawnTextOverride(const FText& NewText)
{
}

void AFortMission::SetTimerComponent(UFortMissionTimerComponent* InTimerComponent)
{
}

void AFortMission::SetTimerElapsedComponent(UFortMissionTimerComponent* InTimerElapsedComponent)
{
}

void AFortMission::SetToSilentDestroy()
{
}

void AFortMission::SetUiVisibility(bool bInIsMissionVisible)
{
}

TArray<AActor*> AFortMission::SpawnAtPlacementActorsAsArray(AFortMission* Mission, bool& bSucceeded)
{
	return TArray<AActor*>();
}

UFortAIEncounterInfo* AFortMission::StartMissionAIEncounter(TSubclassOf<UFortAIEncounterInfo> EncounterTemplate, const TArray<AActor*>& TargetActors, UFortAIAssignmentSettings* AssignmentSettings, FEncounterEnvironmentQueryInfo EnvironmentQueryInfo, AActor* QueryActor, FGameplayTagContainer InjectedTags, FFortEncounterSettings EncounterSettings, int32 ActivationDelay)
{
	return nullptr;
}

UFortAIEncounterInfo* AFortMission::StartMissionAIEncounterFromGeneratedProfile(int32 GeneratedEncounterProfileIndex, const TArray<AActor*>& TargetActors, UFortAIAssignmentSettings* AssignmentSettings, FEncounterEnvironmentQueryInfo EnvironmentQueryInfo, AActor* QueryActor, FGameplayTagContainer InjectedTags, FFortEncounterSettings EncounterSettings, int32 ActivationDelay, bool bUseAssignments)
{
	return nullptr;
}

void AFortMission::StopEncounterSequence(UFortAIEncounterSequence* SequenceToStop)
{
}

void AFortMission::StopMissionAIEncounter(UFortAIEncounterInfo* EncounterToStop)
{
}

void AFortMission::UpdatePlayerTierCompletions(UFortTieredCollectionLayout* TieredCollectionLayout, int32 CompletedTier)
{
}

void AFortMission::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortMission, MissionInfo);
	DOREPLIFETIME(AFortMission, MissionCategory);
	DOREPLIFETIME(AFortMission, UIIndex);
	DOREPLIFETIME(AFortMission, QuestOwnerAccount);
	DOREPLIFETIME(AFortMission, MissionActivationTime);
	DOREPLIFETIME(AFortMission, CurrentFocusData);
	DOREPLIFETIME(AFortMission, bSilentDestroyNextFrame);
	DOREPLIFETIME(AFortMission, ActiveObjectives);
	DOREPLIFETIME(AFortMission, ParticipatingAccounts);
	DOREPLIFETIME(AFortMission, ParticipatingButDisconnectedAccounts);
	DOREPLIFETIME(AFortMission, MissionStatus);
	DOREPLIFETIME(AFortMission, bIsMissionVisible);
	DOREPLIFETIME(AFortMission, MissionAudibility);
	DOREPLIFETIME(AFortMission, MissionGuid);
	DOREPLIFETIME(AFortMission, StartingDay);
	DOREPLIFETIME(AFortMission, ChosenRewardIdx);
	DOREPLIFETIME(AFortMission, PotentialBadgesArray);
}

bool AFortMission::SendMissionEventToObject(UObject* Object, const FFortMissionEvent& MissionEvent)
{
	if (Object == nullptr)
	{
		return false;
	}

	const FName HandlerName(*FString::Printf(TEXT("HandleMissionEvent_%s"), *MissionEvent.EventType.ToString()));
	UFunction* HandlerFunction = Object->FindFunction(HandlerName);
	if (HandlerFunction == nullptr)
	{
		return false;
	}

	FHandleMissionEventParams HandlerParams;
	HandlerParams.MissionGuid = MissionEvent.MissionGuid;
	HandlerParams.ObjectiveHandle = MissionEvent.ObjectiveHandle;
	HandlerParams.Params = MissionEvent.Params;
	HandlerParams.EventFocus = MissionEvent.EventFocus;
	HandlerParams.EventContent = MissionEvent.EventContent;
	HandlerParams.EventInstigator = MissionEvent.EventInstigator;
	HandlerParams.GenericInt = MissionEvent.GenericInt;
	HandlerParams.GenericFloat = MissionEvent.GenericFloat;
	HandlerParams.GenericText = MissionEvent.GenericText;
	HandlerParams.GameplayTags = MissionEvent.GameplayTags;
	HandlerParams.MissionEvent = MissionEvent;
	Object->ProcessEvent(HandlerFunction, &HandlerParams);
	return true;
}

bool AFortMission::IsMissionFinished() const
{
	return static_cast<uint8>(static_cast<uint8>(MissionStatus) - 2) <= 2;
}

AFortObjectiveBase* AFortMission::FindObjectiveByHandle(const FGameplayTagContainer& ObjectiveHandle) const
{
	if (ObjectiveHandle.IsEmpty())
	{
		return nullptr;
	}

	for (int32 ObjectiveIndex = 0; ObjectiveIndex < ActiveObjectives.Num(); ++ObjectiveIndex)
	{
		AFortObjectiveBase* Objective = ActiveObjectives[ObjectiveIndex];
		if (Objective != nullptr && Objective->ObjectiveHandle.HasAll(ObjectiveHandle))
		{
			return Objective;
		}
	}

	return nullptr;
}

void AFortMission::SetMissionStatus(EFortMissionStatus NewStatus)
{
	if (NewStatus == MissionStatus)
	{
		return;
	}

	AFortMissionManager* MissionManager = AFortMissionManager::GetFortMissionManager(GetWorld());
	static const FName UndefinedEventName(TEXT("Undefined"));
	static const FName MissionSucceededEventName(TEXT("MissionSucceeded"));
	static const FName MissionFailedEventName(TEXT("MissionFailed"));
	static const FName MissionNeutralCompletionEventName(TEXT("MissionNeutralCompletion"));

	FFortMissionEvent MissionEvent;
	MissionEvent.EventType = UndefinedEventName;
	switch (NewStatus)
	{
	case EFortMissionStatus::Failed:
	{
		UFortMissionFailedParams* FailedParams = NewObject<UFortMissionFailedParams>(GetTransientPackage());
		FailedParams->FailedMission = this;
		MissionEvent.EventType = MissionFailedEventName;
		MissionEvent.Params = FailedParams;
		break;
	}
	case EFortMissionStatus::Succeeded:
	{
		UFortMissionSucceededParams* SucceededParams = NewObject<UFortMissionSucceededParams>(GetTransientPackage());
		SucceededParams->SucceededMission = this;
		MissionEvent.EventType = MissionSucceededEventName;
		MissionEvent.Params = SucceededParams;
		break;
	}
	case EFortMissionStatus::NeutralCompletion:
	{
		UFortMissionNeutralCompleteParams* NeutralParams = NewObject<UFortMissionNeutralCompleteParams>(GetTransientPackage());
		NeutralParams->NeutrallyCompletedMission = this;
		MissionEvent.EventType = MissionNeutralCompletionEventName;
		MissionEvent.Params = NeutralParams;
		break;
	}
	default:
		break;
	}

	MissionStatus = NewStatus;
	if (MissionManager != nullptr && MissionEvent.EventType != UndefinedEventName)
	{
		MissionManager->ExecuteMissionEvent(MissionEvent);
	}

	UE_LOG(LogFortMission, Log, TEXT("Mission %s: New Mission status is %s"), *GetFName().ToString(), *StaticEnum<EFortMissionStatus>()->GetNameStringByValue(static_cast<int64>(NewStatus)));
}

void AFortMission::HandleMissionEvent(const FFortMissionEvent& InMissionEvent)
{
	if (InMissionEvent.MissionGuid.IsValid() && MissionGuid != InMissionEvent.MissionGuid)
	{
		return;
	}

	static const FName BuildingDamagedEventName(TEXT("BuildingDamaged"));
	static const FName MissionSucceededEventName(TEXT("MissionSucceeded"));
	static const FName MissionFailedEventName(TEXT("MissionFailed"));
	static const FName MissionForceSuccessEventName(TEXT("MissionForceSuccess"));
	static const FName MissionForceFailureEventName(TEXT("MissionForceFailure"));

	FFortMissionEvent MissionEvent(InMissionEvent);

	UFortMissionSucceededParams* SucceededParams = Cast<UFortMissionSucceededParams>(MissionEvent.Params);
	UFortMissionFailedParams* FailedParams = Cast<UFortMissionFailedParams>(MissionEvent.Params);
	UFortMissionNeutralCompleteParams* NeutralParams = Cast<UFortMissionNeutralCompleteParams>(MissionEvent.Params);
	if ((SucceededParams != nullptr && SucceededParams->SucceededMission == this)
		|| (FailedParams != nullptr && FailedParams->FailedMission == this)
		|| (NeutralParams != nullptr && NeutralParams->NeutrallyCompletedMission == this))
	{
		MissionEvent.MissionGuid = MissionGuid;
	}

	if (MissionEvent.EventType == BuildingDamagedEventName && MissionEvent.Params != nullptr)
	{
		if (UFortBuildingDamagedParams* BuildingDamagedParams = Cast<UFortBuildingDamagedParams>(MissionEvent.Params))
		{
			if (AFortPlayerController* DamagingPlayer = Cast<AFortPlayerController>(BuildingDamagedParams->DamagedBy))
			{
				const TWeakObjectPtr<AFortPlayerController> DamagingPlayerKey(DamagingPlayer);
				if (float* DamageDealt = DamageDealtByPlayer.Find(DamagingPlayerKey))
				{
					*DamageDealt = MissionEvent.GenericFloat + *DamageDealt;
				}
				else
				{
					DamageDealtByPlayer.Add(DamagingPlayerKey, MissionEvent.GenericFloat);
				}
			}
		}
	}

	if (!IsMissionFinished() || MissionEvent.EventType == MissionSucceededEventName || MissionEvent.EventType == MissionFailedEventName)
	{
		ScheduleDayPhaseChangeNotification(MissionEvent);
		SendMissionEventToObject(this, MissionEvent);

		if (MissionEvent.ObjectiveHandle.Num() > 0)
		{
			AFortObjectiveBase* Objective = FindObjectiveByHandle(MissionEvent.ObjectiveHandle);
			if (Objective != nullptr && (Objective->bAcceptsMissionEventsWhenFinished || static_cast<uint8>(static_cast<uint8>(Objective->ObjectiveStatus) - 2) > 1))
			{
				Objective->HandleMissionEvent(MissionEvent);
			}
		}
		else
		{
			for (int32 ObjectiveIndex = 0; ObjectiveIndex < ActiveObjectives.Num(); ++ObjectiveIndex)
			{
				AFortObjectiveBase* Objective = ActiveObjectives[ObjectiveIndex];
				if (Objective != nullptr)
				{
					if (Objective->bAcceptsMissionEventsWhenFinished || static_cast<uint8>(static_cast<uint8>(Objective->ObjectiveStatus) - 2) > 1)
					{
						Objective->HandleMissionEvent(MissionEvent);
					}
				}
			}
		}

		if (AFortMissionManager* MissionManager = AFortMissionManager::GetFortMissionManager(GetWorld()))
		{
			TArray<TWeakObjectPtr<UObject>> EventReceivers;
			MissionManager->GetMissionEventReceivers(EventReceivers, MissionGuid);
			if (EventReceivers.Num() > 0)
			{
				MissionManager->DispatchToReceivers(MissionEvent, EventReceivers);
			}

			if (!IsMissionFinished())
			{
				if (MissionEvent.EventType == MissionForceSuccessEventName)
				{
					SetMissionStatus(EFortMissionStatus::Succeeded);
				}
				if (MissionEvent.EventType == MissionForceFailureEventName)
				{
					SetMissionStatus(EFortMissionStatus::Failed);
				}
			}
		}
	}
}

void AFortMission::ScheduleDayPhaseChangeNotification(const FFortMissionEvent& MissionEvent)
{
	static const FName DayPhaseChangeEventName(TEXT("DayPhaseChange"));

	if (GetLocalRole() == ROLE_Authority && MissionEvent.EventType == DayPhaseChangeEventName)
	{
		if (MissionInfo != nullptr && MissionInfo->UnderParBadge != nullptr && MissionInfo->ParTime > 0)
		{
			FTimerHandle NotificationTimerHandle;
			FTimerDelegate NotificationDelegate = FTimerDelegate::CreateLambda([this, MissionEvent]()
			{
				SendDayPhaseChangeNotification(MissionEvent);
			});
			GetWorldTimerManager().SetTimer(NotificationTimerHandle, NotificationDelegate, 1.0f, false, -1.0f);
		}
	}
}

void AFortMission::SendDayPhaseChangeNotification(const FFortMissionEvent& MissionEvent)
{
	if (MissionInfo != nullptr && MissionInfo->UnderParBadge != nullptr && MissionInfo->ParTime > 0 && MissionEvent.Params != nullptr)
	{
		if (UFortDayPhaseChangeParams* DayPhaseChangeParams = Cast<UFortDayPhaseChangeParams>(MissionEvent.Params))
		{
			const int32 DaysRemaining = GetDaysRemainingBeforeOverPar();
			if (DayPhaseChangeParams->NewDayPhase != EFortDayPhase::Morning)
			{
				if (DayPhaseChangeParams->NewDayPhase == EFortDayPhase::Night && DaysRemaining == 1)
				{
					FFortClientAnnouncementData_Basic AnnouncementData;
					AnnouncementData.TitleText = GetMissionName();
					AnnouncementData.DetailText = NSLOCTEXT("AFortMission", "Nightfall Remaining Notification", "Complete before Day Break and get a Bonus Reward!");
					UFortKismetLibrary::BroadcastMessage(this, AnnouncementData, nullptr, true);
				}
			}
			else if (DaysRemaining >= 1)
			{
				const FText DaysRemainingFormat = NSLOCTEXT("AFortMission", "Days Remaining Notification", "Days Left to Finish to get Bonus Rewards: {IntegerValue}");
				FFormatNamedArguments FormatArguments;
				FormatArguments.Add(TEXT("IntegerValue"), FText::AsNumber(DaysRemaining));
				FFortClientAnnouncementData_Basic AnnouncementData;
				AnnouncementData.TitleText = GetMissionName();
				AnnouncementData.DetailText = FText::Format(DaysRemainingFormat, FormatArguments);
				UFortKismetLibrary::BroadcastMessage(this, AnnouncementData, nullptr, true);
			}
		}
	}
}
