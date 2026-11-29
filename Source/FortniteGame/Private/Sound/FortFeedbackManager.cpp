// Copyright Epic Games, Inc. All Rights Reserved.

#include "Sound/FortFeedbackManager.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"
#include "Engine/AssetManager.h"
#include "EngineUtils.h"
#include "FortGameStateZone.h"
#include "FortGameState.h"
#include "Sound/FortPawn_FeedbackAnnouncer.h"
#include "Sound/FortFeedbackBank.h"
#include "Pawns/FortPawn.h"
#include "GameFramework/Controller.h"

DEFINE_LOG_CATEGORY_STATIC(LogFortFeedback, Log, All);

static const TCHAR* const FeedbackManagerCanonicalEventNames[] =
{
	TEXT("FortUnderAttack"),
	TEXT("Nightfall"),
	TEXT("Daybreak"),
	TEXT("SpottedHusk"),
	TEXT("SpottedSmasher"),
	TEXT("SpottedTroll"),
	TEXT("SpottedTaker"),
	TEXT("SpottedFlinger"),
	TEXT("SpottedPlayer"),
	TEXT("SpottedRiftOpening"),
	TEXT("Died"),
	TEXT("PlayerDied"),
	TEXT("KilledEnemy"),
	TEXT("KilledEnemyCritical"),
	TEXT("TookDamage"),
	TEXT("TookDamageLarge"),
	TEXT("LowHealth"),
	TEXT("ReplenishedHealth"),
	TEXT("OutOfAmmo"),
	TEXT("FoundAmmo"),
	TEXT("FoundWeapon"),
	TEXT("FoundHealth"),
	TEXT("EnterBuildMode"),
	TEXT("EnterCombatMode"),
	TEXT("CannotPerformAction"),
	TEXT("Spawn"),
	TEXT("Search"),
	TEXT("Fall"),
	TEXT("ThirtySecondsUntilNight"),
	TEXT("TwoMinutesUntilNight"),
	TEXT("ThirtySecondsUntilDawn"),
	TEXT("BreatherStarted"),
	TEXT("BreatherEnded"),
	TEXT("OutOfStamina"),
	TEXT("GiftSent"),
	TEXT("GiftReceived"),
	TEXT("Stunned"),
	TEXT("MarkedForDeath"),
	TEXT("LaunchInAir"),
	TEXT("CharacterSelected"),
	TEXT("LastClip"),
	TEXT("Resurrected"),
	TEXT("FortBuildingDestroyed"),
};

static TMap<TWeakObjectPtr<UObject>, FName> RetainedSpokenLineAssets;

float FFortFeedbackAction::GetMinReplayTime() const
{
	return 0.0f;
}

float FFortFeedbackAction::GetMinReplayTimeForSpeaker() const
{
	return 0.0f;
}

const FFortFeedbackLine* FFortFeedbackAction::GetRandomLine(int32 Context) const
{
	TArray<int32> MatchingIndices;
	for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
	{
		if (Context == FFC_None_Max || Lines[LineIndex].Context == Context)
		{
			MatchingIndices.Add(LineIndex);
		}
	}

	if (MatchingIndices.Num() > 0)
	{
		return &Lines[MatchingIndices[FMath::RandHelper(MatchingIndices.Num())]];
	}

	return nullptr;
}

float FFortFeedbackActionBankDefined::GetMinReplayTime() const
{
	return MinReplayTime;
}

float FFortFeedbackActionBankDefined::GetMinReplayTimeForSpeaker() const
{
	return MinReplayTimeForSpeaker;
}

AFortFeedbackManager::AFortFeedbackManager()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetRemoteRoleForBackwardsCompat(ROLE_SimulatedProxy);
	bUsesStWFeedbackEvents = true;
}

void AFortFeedbackManager::PostLoad()
{
	Super::PostLoad();
	RebuildFeedbackEvents();
}

void AFortFeedbackManager::RebuildFeedbackEvents()
{
	TArray<FFortFeedbackEventData> PreviousEvents = MoveTemp(FeedbackEvents);
	FeedbackEvents.Reset();

	for (const TCHAR* EventNameString : FeedbackManagerCanonicalEventNames)
	{
		const FName EventName(EventNameString);
		FFortFeedbackEventData EventData;
		EventData.Handle.bReadOnly = true;
		EventData.Handle.BroadcastFilterOverride = FFBF_None_Max;
		EventData.ChanceToPlay = 1.0f;
		EventData.MinReplayTime = 0.0f;
		EventData.MinReplayTimeForSpeaker = 0.0f;
		EventData.MaxWitnessDistance = 5000.0f;
		EventData.bInterruptCurrentLine = true;
		EventData.bCanBeInterrupted = true;
		EventData.bCanQue = true;
		EventData.MultiplayerBroadcastFilter = FFBF_None_Max;
		EventData.ContextSelectionMethod = FFSM_Instigator;
		EventData.FeedbackDelay = 0.0f;
		EventData.TimeLastPlayed = 0.0f;

		const int32 PreviousIndex = PreviousEvents.IndexOfByPredicate([EventName](const FFortFeedbackEventData& Previous)
		{
			return Previous.Handle.EventName == EventName;
		});
		if (PreviousIndex != INDEX_NONE)
		{
			EventData = PreviousEvents[PreviousIndex];
			PreviousEvents.RemoveAt(PreviousIndex);
		}
		else
		{
			EventData.Handle.EventName = EventName;
		}

		EventData.Handle.bReadOnly = true;
		FeedbackEvents.Add(EventData);
	}

	MapEvents();
}

void AFortFeedbackManager::RegisterSpokenLineAssets(const FFortSpokenLine& Line)
{
	const FName ManagerName = GetFName();
	if (Line.Audio != nullptr)
	{
		RetainedSpokenLineAssets.Add(Line.Audio, ManagerName);
	}
	if (Line.AnimMontage != nullptr)
	{
		RetainedSpokenLineAssets.Add(Line.AnimMontage, ManagerName);
	}
	if (Line.AnimSequence != nullptr)
	{
		RetainedSpokenLineAssets.Add(Line.AnimSequence, ManagerName);
	}
}

void AFortFeedbackManager::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	MapEvents();
}

void AFortFeedbackManager::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority())
	{
		if (ensure(AnnouncerPawnClass))
		{
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			SpawnParameters.bNoFail = true;
			Announcer = GetWorld()->SpawnActor<AFortPawn_FeedbackAnnouncer>(AnnouncerPawnClass, SpawnParameters);
		}
	}
}

void AFortFeedbackManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	LoadedFeedbackLines.Empty();
	Super::EndPlay(EndPlayReason);
}

AFortPawn_FeedbackAnnouncer* AFortFeedbackManager::GetAnnouncerPawn(UObject* WorldContextObject)
{
	const AFortFeedbackManager* Manager = GetFeedbackManager(WorldContextObject);
	return Manager ? Manager->Announcer.Get() : nullptr;
}

AFortFeedbackManager* AFortFeedbackManager::GetFeedbackManager(const UObject* WorldContextObject)
{
	if (WorldContextObject == nullptr)
	{
		return nullptr;
	}

	UWorld* World = WorldContextObject->GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}

	AFortGameStateZone* GameState = Cast<AFortGameStateZone>(World->GetGameState());
	if (GameState == nullptr)
	{
		return nullptr;
	}

	return GameState->FeedbackManager;
}

void AFortFeedbackManager::SuppressProceduralFeedback(const TArray<AController*>& ControllersToSuppress)
{
	SuppressedControllers.Empty();
	for (AController* Controller : ControllersToSuppress)
	{
		SuppressedControllers.Add(Controller);
	}
}

void AFortFeedbackManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortFeedbackManager, Announcer);
	DOREPLIFETIME(AFortFeedbackManager, SuppressedControllers);
}

void AFortFeedbackManager::MapEvents()
{
	if (IsRunningCommandlet() && FeedbackEventsLookup.Num() != 0)
	{
		UE_LOG(LogFortFeedback, Warning, TEXT("AFortFeedbackManager::MapEvents(): FeedbackEventsLookup.Num() != 0 during commandlet run (%i)"), FeedbackEventsLookup.Num());
		return;
	}

	for (const TCHAR* EventNameString : FeedbackManagerCanonicalEventNames)
	{
		const FName EventName(EventNameString);
		const int32 EventIndex = FeedbackEvents.IndexOfByPredicate([EventName](const FFortFeedbackEventData& Data)
		{
			return Data.Handle.EventName == EventName;
		});
		if (EventIndex != INDEX_NONE)
		{
			FeedbackEventsLookup.Add(EventName, EventIndex);
		}
	}

	for (int32 BankEventIndex = 0; BankEventIndex < BankDefinedFeedbackEvents.Num(); ++BankEventIndex)
	{
		const FName EventName = BankDefinedFeedbackEvents[BankEventIndex].Handle.EventName;
		int32 EventIndex = FeedbackEvents.IndexOfByPredicate([EventName](const FFortFeedbackEventData& Data)
		{
			return Data.Handle.EventName == EventName;
		});
		if (EventIndex == INDEX_NONE)
		{
			EventIndex = FeedbackEvents.Add(BankDefinedFeedbackEvents[BankEventIndex]);
		}
		FeedbackEventsLookup.Add(EventName, EventIndex);
	}
}

FFortFeedbackEventData* AFortFeedbackManager::FindEventData(const FFortFeedbackHandle& Handle)
{
	const int32* EventIndex = FeedbackEventsLookup.Find(Handle.EventName);
	if (EventIndex == nullptr)
	{
		return nullptr;
	}
	return &FeedbackEvents[*EventIndex];
}

bool AFortFeedbackManager::IsControllerSuppressed(const AController* Controller) const
{
	if (Controller == nullptr)
	{
		return false;
	}

	for (const TWeakObjectPtr<AController>& SuppressedController : SuppressedControllers)
	{
		if (SuppressedController.IsValid() && SuppressedController.Get() == Controller)
		{
			return true;
		}
	}
	return false;
}

void AFortFeedbackManager::TriggerFeedbackEvent(FFortFeedbackHandle Handle, AFortPawn* InstigatorPawn, AFortPawn* Recipient, float OverriddenDelay, bool bOverriddenQueuing, bool bAllowReplication)
{
	FFortFeedbackEventData* EventData = FindEventData(Handle);
	if (EventData != nullptr)
	{
		AController* InstigatorController = InstigatorPawn ? InstigatorPawn->GetController() : nullptr;
		AController* RecipientController = Recipient ? Recipient->GetController() : nullptr;

		if (EventData->ContextSelectionMethod == FFSM_Instigator && IsControllerSuppressed(InstigatorController))
		{
			return;
		}

		if (EventData->ContextSelectionMethod != FFSM_Recipient || !IsControllerSuppressed(RecipientController))
		{
			const float* LastPlayedTime = EventLastPlayedTimes.Find(Handle.EventName);
			float SpeakerLastPlayedTime = -1.0f;
			if (EventData->ContextSelectionMethod == FFSM_Instigator)
			{
				if (InstigatorPawn != nullptr)
				{
					SpeakerLastPlayedTime = InstigatorPawn->GetFeedbackEventLastPlayedTime(Handle.EventName);
				}
			}
			else if (EventData->ContextSelectionMethod == FFSM_Recipient && Recipient != nullptr)
			{
				SpeakerLastPlayedTime = Recipient->GetFeedbackEventLastPlayedTime(Handle.EventName);
			}

			const float TimeSeconds = GetWorld()->GetTimeSeconds();
			if (FMath::FRand() <= EventData->ChanceToPlay
				&& (LastPlayedTime == nullptr || (TimeSeconds - *LastPlayedTime) >= EventData->MinReplayTime)
				&& (SpeakerLastPlayedTime == -1.0f || (TimeSeconds - SpeakerLastPlayedTime) >= EventData->MinReplayTimeForSpeaker))
			{
				FFortFeedbackEvent Event;
				Event.Instigator = InstigatorPawn;
				Event.Recipient = Recipient;
				Event.Handle = Handle;
				Event.Delay = OverriddenDelay > 0.0f ? OverriddenDelay : EventData->FeedbackDelay;
				Event.bOverriddenQueuing = bOverriddenQueuing;
				HandleFeedbackEvent(Event, bAllowReplication);
			}

			if (HasAuthority() && Recipient != nullptr)
			{
				const FName EventName = Handle.EventName;
				if (EventName == FName(TEXT("SpottedHusk"))
					|| EventName == FName(TEXT("SpottedSmasher"))
					|| EventName == FName(TEXT("SpottedTroll"))
					|| EventName == FName(TEXT("SpottedTaker"))
					|| EventName == FName(TEXT("SpottedFlinger")))
				{
					Recipient->Spot();
				}
			}
		}
	}
	else if (InstigatorPawn != nullptr)
	{
		UFortFeedbackBank* Bank = InstigatorPawn->GetFeedbackBank();
		if (Bank != nullptr)
		{
			const FFortFeedbackAction* Action = Bank->FindFeedbackAction(Handle);
			if (Action != nullptr)
			{
				const float* LastPlayedTime = EventLastPlayedTimes.Find(Handle.EventName);
				const float SpeakerLastPlayedTime = InstigatorPawn->GetFeedbackEventLastPlayedTime(Handle.EventName);
				const float TimeSeconds = GetWorld()->GetTimeSeconds();
				if ((LastPlayedTime == nullptr || (TimeSeconds - *LastPlayedTime) >= Action->GetMinReplayTime())
					&& (SpeakerLastPlayedTime == -1.0f || (TimeSeconds - SpeakerLastPlayedTime) >= Action->GetMinReplayTimeForSpeaker()))
				{
					FFortFeedbackEvent Event;
					Event.Instigator = InstigatorPawn;
					Event.Recipient = Recipient;
					Event.Handle = Handle;
					Event.Handle.FeedbackBank = Bank;
					Event.Delay = FMath::Max(OverriddenDelay, 0.0f);
					Event.bOverriddenQueuing = bOverriddenQueuing;
					HandleFeedbackEvent(Event, bAllowReplication);
				}
			}
		}
	}
}

void AFortFeedbackManager::HandleFeedbackEvent(FFortFeedbackEvent& Event, bool bAllowReplication)
{
	FName EventName = Event.Handle.EventName;
	FFortFeedbackEventData* EventData = FindEventData(Event.Handle);

	bool bInterruptCurrentLine = false;
	bool bCanBeInterrupted = false;
	bool bCanQue = true;
	int32 BroadcastFilter = FFBF_None_Max;
	if (EventData != nullptr && Event.bOverriddenQueuing)
	{
		bInterruptCurrentLine = EventData->bInterruptCurrentLine;
		bCanBeInterrupted = EventData->bCanBeInterrupted;
		bCanQue = EventData->bCanQue;
		BroadcastFilter = Event.Handle.BroadcastFilterOverride;
		if (BroadcastFilter == FFBF_None_Max)
		{
			BroadcastFilter = EventData->MultiplayerBroadcastFilter;
		}
	}

	if (Event.Handle.FeedbackBank != nullptr)
	{
		AFortPawn* Speaker = Event.Instigator;
		if (Speaker != nullptr)
		{
			UFortFeedbackBank* Bank = Speaker->GetFeedbackBank();
			if (Bank != nullptr)
			{
				const FFortFeedbackAction* Action = Bank->FindFeedbackAction(Event.Handle);
				if (Action != nullptr)
				{
					const FFortFeedbackLine* Line = Action->GetRandomLine(FFC_Instigator);
					if (Line != nullptr)
					{
						PlayFeedbackLine(*Line, Event.Instigator, Event.Recipient, EventName, BroadcastFilter, Event.Delay, bInterruptCurrentLine, bCanBeInterrupted, bCanQue, bAllowReplication);
					}
				}
			}
			return;
		}
	}

	TArray<AFortPawn*> Speakers;
	const int32 Context = SelectSpeakers(Event, Speakers);
	for (AFortPawn* Speaker : Speakers)
	{
		if (Speaker == nullptr || Speaker->GetFeedbackBank() == nullptr)
		{
			continue;
		}

		const FFortFeedbackAction* Action = Speaker->GetFeedbackBank()->FindFeedbackAction(Event.Handle);
		if (Action == nullptr)
		{
			continue;
		}

		const FFortFeedbackLine* Line = Action->GetRandomLine(Context);
		if (Line == nullptr)
		{
			continue;
		}

		AFortPawn* Addressee = nullptr;
		if (Line->Addressee == FFA_Instigator)
		{
			Addressee = Event.Instigator;
		}
		else if (Line->Addressee == FFA_Recipient)
		{
			Addressee = Event.Recipient;
		}

		if (EventData != nullptr)
		{
			PlayFeedbackLine(*Line, Speaker, Addressee, EventName, BroadcastFilter, Event.Delay, bInterruptCurrentLine, bCanBeInterrupted, bCanQue, bAllowReplication);
		}
	}
}

static bool BankHasContext(const UFortFeedbackBank* Bank, const FFortFeedbackHandle& Handle, int32 Context)
{
	const FFortFeedbackAction* Action = Bank->FindFeedbackAction(Handle);
	if (Action == nullptr || Action->Lines.Num() <= 0)
	{
		return false;
	}

	if (Context == FFC_None_Max)
	{
		return true;
	}

	for (const FFortFeedbackLine& Line : Action->Lines)
	{
		if (Line.Context == Context)
		{
			return true;
		}
	}
	return false;
}

static void CollectBankContexts(const UFortFeedbackBank* Bank, const FFortFeedbackHandle& Handle, TArray<int32>& OutContexts)
{
	const FFortFeedbackAction* Action = Bank->FindFeedbackAction(Handle);
	if (Action != nullptr)
	{
		for (const FFortFeedbackLine& Line : Action->Lines)
		{
			OutContexts.AddUnique(Line.Context);
		}
	}
}

static void PickWitnessSpeakers(TArray<AFortPawn*>& Candidates, const FFortFeedbackHandle& Handle, int32 Context, TArray<AFortPawn*>& OutSpeakers)
{
	while (Candidates.Num() > 0)
	{
		const int32 CandidateIndex = FMath::RandHelper(Candidates.Num());
		AFortPawn* Candidate = Candidates[CandidateIndex];
		if (Candidate->GetFeedbackBank() != nullptr && BankHasContext(Candidate->GetFeedbackBank(), Handle, Context))
		{
			OutSpeakers.Add(Candidate);
		}
		Candidates.RemoveAt(CandidateIndex);
	}
}

int32 AFortFeedbackManager::SelectSpeakers(FFortFeedbackEvent& Event, TArray<AFortPawn*>& OutSpeakers)
{
	int32 Context = FFC_None_Max;
	FFortFeedbackEventData* EventData = FindEventData(Event.Handle);
	if (EventData == nullptr)
	{
		return Context;
	}

	int32 SelectionMethod = EventData->ContextSelectionMethod;
	if (SelectionMethod == FFSM_Random)
	{
		SelectionMethod = FMath::RandHelper(4);
	}

	switch (SelectionMethod)
	{
	case FFSM_Instigator:
		if (Event.Instigator != nullptr)
		{
			OutSpeakers.Add(Event.Instigator);
			Context = FFC_Instigator;
		}
		break;
	case FFSM_Recipient:
		if (Event.Recipient != nullptr)
		{
			OutSpeakers.Add(Event.Recipient);
			Context = FFC_Recipient;
		}
		break;
	case FFSM_TeamWitness:
		if (GetWorld() != nullptr)
		{
			TArray<AFortPawn*> Teammates;
			TArray<AFortPawn*> Enemies;
			FindWitnesses(Event, Teammates, Enemies);
			if (Teammates.Num() > 0)
			{
				PickWitnessSpeakers(Teammates, Event.Handle, FFC_TeamWitness, OutSpeakers);
				Context = OutSpeakers.Num() > 0 ? FFC_TeamWitness : FFC_None_Max;
			}
		}
		break;
	case FFSM_EnemyWitness:
		if (GetWorld() != nullptr)
		{
			TArray<AFortPawn*> Teammates;
			TArray<AFortPawn*> Enemies;
			FindWitnesses(Event, Teammates, Enemies);
			if (Enemies.Num() > 0)
			{
				PickWitnessSpeakers(Enemies, Event.Handle, FFC_EnemyWitness, OutSpeakers);
				Context = OutSpeakers.Num() > 0 ? FFC_EnemyWitness : FFC_None_Max;
			}
		}
		break;
	case FFSM_AllPawns:
		if (GetWorld() != nullptr)
		{
			TArray<AFortPawn*> Teammates;
			TArray<AFortPawn*> Enemies;
			FindWitnesses(Event, Teammates, Enemies);
			OutSpeakers.Append(Enemies);
			OutSpeakers.Append(Teammates);
			Context = OutSpeakers.Num() > 0 ? FFC_AllPawns : FFC_None_Max;
		}
		break;
	case FFSM_Announcer:
		if (Announcer != nullptr)
		{
			OutSpeakers.Add(Announcer);
		}
		Context = FFC_Announcer;
		break;
	case FFSM_Priority_IRTE:
		{
			TArray<int32> InstigatorContexts;
			if (Event.Instigator != nullptr && Event.Instigator->GetFeedbackBank() != nullptr)
			{
				CollectBankContexts(Event.Instigator->GetFeedbackBank(), Event.Handle, InstigatorContexts);
			}

			TArray<int32> RecipientContexts;
			if (Event.Recipient != nullptr && Event.Recipient->GetFeedbackBank() != nullptr)
			{
				CollectBankContexts(Event.Recipient->GetFeedbackBank(), Event.Handle, RecipientContexts);
			}

			if (Event.Instigator != nullptr && InstigatorContexts.Contains(FFC_Instigator))
			{
				OutSpeakers.Add(Event.Instigator);
				Context = FFC_Instigator;
			}
			else if (Event.Recipient != nullptr && RecipientContexts.Contains(FFC_Recipient))
			{
				OutSpeakers.Add(Event.Recipient);
				Context = FFC_Recipient;
			}
			else if (GetWorld() != nullptr)
			{
				TArray<AFortPawn*> Teammates;
				TArray<AFortPawn*> Enemies;
				FindWitnesses(Event, Teammates, Enemies);
				if (Teammates.Num() > 0)
				{
					PickWitnessSpeakers(Teammates, Event.Handle, FFC_TeamWitness, OutSpeakers);
					Context = OutSpeakers.Num() > 0 ? FFC_TeamWitness : FFC_None_Max;
				}
				if (Enemies.Num() > 0)
				{
					PickWitnessSpeakers(Enemies, Event.Handle, FFC_EnemyWitness, OutSpeakers);
					if (OutSpeakers.Num() > 0)
					{
						Context = FFC_EnemyWitness;
					}
				}
			}
		}
		break;
	default:
		break;
	}

	return Context;
}

void AFortFeedbackManager::FindWitnesses(FFortFeedbackEvent& Event, TArray<AFortPawn*>& OutTeammates, TArray<AFortPawn*>& OutEnemies)
{
	FFortFeedbackEventData* EventData = FindEventData(Event.Handle);
	if (EventData == nullptr)
	{
		return;
	}

	FVector Origin = FVector::ZeroVector;
	if (Event.Instigator != nullptr)
	{
		Origin = Event.Instigator->GetActorLocation();
	}
	else if (Event.Recipient != nullptr)
	{
		Origin = Event.Recipient->GetActorLocation();
	}
	else if (EventData->ContextSelectionMethod != FFSM_AllPawns)
	{
		return;
	}

	for (TActorIterator<AFortPawn> PawnIterator(GetWorld()); PawnIterator; ++PawnIterator)
	{
		AFortPawn* Pawn = *PawnIterator;
		if (Pawn->GetFeedbackBank() == nullptr || Pawn->GetHealth() <= 0.0f || Pawn->bIsDying || !IsValid(Pawn))
		{
			continue;
		}

		if (EventData->ContextSelectionMethod != FFSM_AllPawns)
		{
			if (FVector::DistSquared(Pawn->GetActorLocation(), Origin) > FMath::Square(EventData->MaxWitnessDistance))
			{
				continue;
			}
		}

		AFortGameState* GameState = GetWorld()->GetGameState<AFortGameState>();
		if (GameState != nullptr && GameState->OnSameTeam(Event.Instigator, Pawn))
		{
			if (Event.Instigator == Pawn)
			{
				continue;
			}
			OutTeammates.Add(Pawn);
		}
		else
		{
			OutEnemies.Add(Pawn);
		}
	}
}

void AFortFeedbackManager::PlayFeedbackLine(const FFortFeedbackLine& Line, AFortPawn* Speaker, AFortPawn* Addressee, FName EventName, int32 BroadcastFilter, float Delay, bool bInterruptCurrentLine, bool bCanBeInterrupted, bool bCanQue, bool bAllowReplication)
{
	const TSharedPtr<FStreamableHandle>* ExistingHandle = LoadedFeedbackLines.Find(Line);
	if (ExistingHandle != nullptr && ExistingHandle->IsValid() && (*ExistingHandle)->HasLoadCompleted())
	{
		PlaySpokenLine(Line, Speaker, Addressee, EventName, BroadcastFilter, Delay, bInterruptCurrentLine, bCanBeInterrupted, bCanQue, bAllowReplication);
		return;
	}

	if (ExistingHandle != nullptr && ExistingHandle->IsValid())
	{
		UE_LOG(LogFortFeedback, Log, TEXT("PlayFeedbackLine is skipping line, new request came before already requested loading has finished. EventName: %s, Speaker: %s, Addressee: %s"), *EventName.ToString(), Speaker ? *Speaker->GetName() : TEXT("None"), Addressee ? *Addressee->GetName() : TEXT("None"));
		return;
	}

	TWeakObjectPtr<AFortPawn> WeakSpeaker(Speaker);
	TWeakObjectPtr<AFortPawn> WeakAddressee(Addressee);
	FStreamableDelegate Delegate = FStreamableDelegate::CreateWeakLambda(this, [this, Line, WeakSpeaker, WeakAddressee, EventName, BroadcastFilter, Delay, bInterruptCurrentLine, bCanBeInterrupted, bCanQue, bAllowReplication]()
	{
		OnFeedbackLineLoaded(Line, WeakSpeaker, WeakAddressee, EventName, BroadcastFilter, Delay, bInterruptCurrentLine, bCanBeInterrupted, bCanQue, bAllowReplication);
	});

	TArray<FSoftObjectPath> AssetsToLoad;
	if (!Line.Audio.ToSoftObjectPath().IsNull())
	{
		AssetsToLoad.Add(Line.Audio.ToSoftObjectPath());
	}
	if (!Line.AnimSequence.ToSoftObjectPath().IsNull())
	{
		AssetsToLoad.Add(Line.AnimSequence.ToSoftObjectPath());
	}
	if (!Line.AnimMontage.ToSoftObjectPath().IsNull())
	{
		AssetsToLoad.Add(Line.AnimMontage.ToSoftObjectPath());
	}

	TSharedPtr<FStreamableHandle> NewHandle;
	if (AssetsToLoad.Num() <= 0)
	{
		UE_LOG(LogFortFeedback, Verbose, TEXT("PlayFeedbackLine called for a line with no assets references so no line will be spoken. EventName: %s, Speaker: %s, Addressee: %s"), *EventName.ToString(), Speaker ? *Speaker->GetName() : TEXT("None"), Addressee ? *Addressee->GetName() : TEXT("None"));
	}
	else
	{
		NewHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(AssetsToLoad, Delegate, FStreamableManager::DefaultAsyncLoadPriority, false, false, TEXT("FeedbackLines"));
	}

	LoadedFeedbackLines.Add(Line, NewHandle);
}

void AFortFeedbackManager::OnFeedbackLineLoaded(FFortFeedbackLine Line, TWeakObjectPtr<AFortPawn> Speaker, TWeakObjectPtr<AFortPawn> Addressee, FName EventName, int32 BroadcastFilter, float Delay, bool bInterruptCurrentLine, bool bCanBeInterrupted, bool bCanQue, bool bAllowReplication)
{
	if (!Speaker.IsValid() || Speaker.IsStale())
	{
		UE_LOG(LogFortFeedback, Log, TEXT("FeedbackEventLoaded called with a stale or invalid Speaker, so no line will be spoken. EventName %s, Audio %s"), *EventName.ToString(), *Line.Audio.ToString());
		return;
	}

	PlaySpokenLine(Line, Speaker.Get(), Addressee.Get(), EventName, BroadcastFilter, Delay, bInterruptCurrentLine, bCanBeInterrupted, bCanQue, bAllowReplication);
}

void AFortFeedbackManager::PlaySpokenLine(const FFortFeedbackLine& Line, AFortPawn* Speaker, AFortPawn* Addressee, FName EventName, int32 BroadcastFilter, float Delay, bool bInterruptCurrentLine, bool bCanBeInterrupted, bool bCanQue, bool bAllowReplication)
{
	FFortSpokenLine SpokenLine;
	SpokenLine.Audio = Line.Audio.Get();
	SpokenLine.AnimMontage = Line.AnimMontage.Get();
	SpokenLine.AnimSequence = Line.AnimSequence.Get();
	SpokenLine.Addressee = Addressee;
	SpokenLine.BroadcastFilter = static_cast<EFortFeedbackBroadcastFilter>(BroadcastFilter);
	SpokenLine.Delay = Delay;
	SpokenLine.bInterruptCurrentLine = bInterruptCurrentLine;
	SpokenLine.bCanBeInterrupted = bCanBeInterrupted;
	SpokenLine.bCanQue = bCanQue;

	if (Speaker != nullptr && SpokenLine.Audio != nullptr)
	{
		if (Speaker->PlayFeedbackLine(SpokenLine, bAllowReplication))
		{
			const float TimeSeconds = GetWorld()->GetTimeSeconds();
			EventLastPlayedTimes.Add(EventName, TimeSeconds);
			Speaker->SetFeedbackEventLastPlayedTime(EventName, TimeSeconds);
		}
	}
}
