// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortAthenaMutator_SpecialEventTODM.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FortAthenaMutator_SpecialEvent.h"
#include "FortGameStateBase.h"
#include "FortTimeOfDayManagerInterface.h"
#include "GameFramework/Info.h"
#include "Misc/Timespan.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "SpecialEventGameplayLibrary.h"
#include "SpecialEventPhase.h"
#include "SpecialEventScript.h"
#include "TimerManager.h"
#include "UObject/Package.h"

DEFINE_LOG_CATEGORY_STATIC(LogFortMutatorSpecialEventTODM, Log, All);

template <typename FuncType>
static void ForEachTimeOfDayManager(UWorld* World, FuncType&& Func)
{
	if (World)
	{
		for (TActorIterator<AInfo> It(World); It; ++It)
		{
			if (It->Implements<UFortTimeOfDayManagerInterface>())
			{
				TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager(*It);
				if (TimeOfDayManager)
				{
					Func(TimeOfDayManager);
				}
			}
		}
	}
}

AFortAthenaMutator_SpecialEventTODM::AFortAthenaMutator_SpecialEventTODM(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, PhaseIndexInProgress(INDEX_NONE)
	, SubphaseIndexInProgress(INDEX_NONE)
	, bDebug(false)
{
	bMutatesGameState = true;
	SetMutatorActive(true);
	bReplicates = true;
	bAlwaysRelevant = true;
}

void AFortAthenaMutator_SpecialEventTODM::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortAthenaMutator_SpecialEventTODM, PhaseIndexInProgress);
	DOREPLIFETIME(AFortAthenaMutator_SpecialEventTODM, SubphaseIndexInProgress);
	DOREPLIFETIME(AFortAthenaMutator_SpecialEventTODM, SpawnedTODM);
	DOREPLIFETIME(AFortAthenaMutator_SpecialEventTODM, bDebug);
}

void AFortAthenaMutator_SpecialEventTODM::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: WaitForSpecialEventScript..."), ANSI_TO_TCHAR(__FUNCTION__));
		WaitForSpecialEventScript();
	}
}

void AFortAthenaMutator_SpecialEventTODM::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	if (SpecialEventScript)
	{
		SpecialEventScript->OnSpecialEventPhaseActivated.RemoveAll(this);
	}
}

void AFortAthenaMutator_SpecialEventTODM::WaitForSpecialEventScript()
{
	if (!HasAuthority())
	{
		return;
	}

	if (AFortAthenaMutator_SpecialEvent* SpecialEventMutator = USpecialEventGameplayLibrary::GetSpecialEventMutator(this))
	{
		SpecialEventScript = SpecialEventMutator->GetScript();
		if (SpecialEventScript)
		{
			UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: Found SpecialEventScript [%s]"), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(SpecialEventScript));

			SpecialEventScript->OnSpecialEventPhaseActivated.AddUniqueDynamic(this, &AFortAthenaMutator_SpecialEventTODM::OnPhaseActivated);

			for (int32 PhaseDataIndex = PhaseDataArray.Num() - 1; PhaseDataIndex >= 0; --PhaseDataIndex)
			{
				FSpecialEventTODMPhaseData& PhaseData = PhaseDataArray[PhaseDataIndex];
				const int32 PhaseIndex = SpecialEventScript->PhaseInfoArray.IndexOfByPredicate([&PhaseData](const FPhaseInfo& PhaseInfo)
				{
					return PhaseInfo.PhaseTag.MatchesTagExact(PhaseData.PhaseTag);
				});
				const FPhaseInfo* PhaseInfo = SpecialEventScript->PhaseInfoArray.IsValidIndex(PhaseIndex) ? &SpecialEventScript->PhaseInfoArray[PhaseIndex] : nullptr;
				if (PhaseIndex < 0 || PhaseInfo == nullptr)
				{
					UE_LOG(LogFortMutatorSpecialEventTODM, Error, TEXT("%s: PhaseDataArray[%d].PhaseTag [%s] not found in SpecialEventScript [%s]"), ANSI_TO_TCHAR(__FUNCTION__), PhaseDataIndex, *PhaseData.PhaseTag.ToString(), *GetNameSafe(SpecialEventScript));
					PhaseDataArray.RemoveAt(PhaseDataIndex);
				}
				else
				{
					PhaseData.PhaseIndex = PhaseIndex;
				}
			}

			const int32 ActivePhaseIndex = SpecialEventScript->GetActivePhaseIndex();
			if (ActivePhaseIndex >= 0)
			{
				const FPhaseInfo* ActivePhaseInfo = SpecialEventScript->PhaseInfoArray.IsValidIndex(ActivePhaseIndex) ? &SpecialEventScript->PhaseInfoArray[ActivePhaseIndex] : nullptr;
				TObjectPtr<ASpecialEventPhase> ActivePhase = ActivePhaseInfo ? ActivePhaseInfo->PhaseActor : nullptr;
				if (ActivePhase && (ActivePhase->PhaseState == ESpecialEventPhaseState::Active || ActivePhase->PhaseState == ESpecialEventPhaseState::Deactivated))
				{
					UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: Manually calling OnPhaseActivated for %s"), ANSI_TO_TCHAR(__FUNCTION__), *GetPhaseString(ActivePhaseIndex));
					OnPhaseActivated(SpecialEventScript, ActivePhase);
				}
			}
			return;
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(this, &AFortAthenaMutator_SpecialEventTODM::WaitForSpecialEventScript);
	}
}

void AFortAthenaMutator_SpecialEventTODM::OnPhaseActivated(ASpecialEventScript* InSpecialEventScript, ASpecialEventPhase* InSpecialEventPhase)
{
	if (HasAuthority())
	{
		if (!ensure(InSpecialEventScript) || !ensure(InSpecialEventPhase) || !ensure(SpecialEventScript))
		{
			return;
		}

		const int32 NewPhaseIndex = SpecialEventScript->PhaseInfoArray.IndexOfByPredicate([InSpecialEventPhase](const FPhaseInfo& PhaseInfo)
		{
			return PhaseInfo.PhaseActor == InSpecialEventPhase;
		});

		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s ScriptActor [%s] PhaseActor [%s]"), ANSI_TO_TCHAR(__FUNCTION__), *GetPhaseString(NewPhaseIndex), *InSpecialEventScript->GetName(), *InSpecialEventPhase->GetName());

		if (ensure(InSpecialEventScript == SpecialEventScript))
		{
			if (ensure(NewPhaseIndex >= 0) || ensure(NewPhaseIndex > PhaseIndexInProgress))
			{
				const bool bPhaseAlreadyInProgress = PhaseIndexInProgress != INDEX_NONE;
				if (PhaseIndexInProgress == INDEX_NONE)
				{
					PhaseIndexInProgress = 0;
					StartPhase(PhaseIndexInProgress);
				}

				const int32 PreviousPhaseIndexInProgress = PhaseIndexInProgress;
				while (PhaseIndexInProgress < NewPhaseIndex)
				{
					SkipPhase(bPhaseAlreadyInProgress);
					++PhaseIndexInProgress;
				}

				if (PhaseIndexInProgress != PreviousPhaseIndexInProgress)
				{
					if (bDebug)
					{
						MARK_PROPERTY_DIRTY_FROM_NAME(AFortAthenaMutator_SpecialEventTODM, PhaseIndexInProgress, this);
					}
					StartPhase(PhaseIndexInProgress);
				}
			}
		}
	}
}

void AFortAthenaMutator_SpecialEventTODM::StartPhase(int32 PhaseIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s"), ANSI_TO_TCHAR(__FUNCTION__), *GetPhaseString(PhaseIndex));

	if (!ensure(PhaseIndex >= 0))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!ensure(World))
	{
		return;
	}

	if (!ensure(SubphaseIndexInProgress == INDEX_NONE))
	{
		SubphaseIndexInProgress = INDEX_NONE;
		if (bDebug)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(AFortAthenaMutator_SpecialEventTODM, SubphaseIndexInProgress, this);
		}
	}

	if (!ensure(!World->GetTimerManager().IsTimerActive(SubphaseTimerHandle)))
	{
		World->GetTimerManager().ClearTimer(SubphaseTimerHandle);
	}

	FSpecialEventTODMPhaseData* PhaseData = GetPhaseData(PhaseIndex);
	if (PhaseData && PhaseData->SubphaseDataArray.Num() != 0)
	{
		PhaseData->SubphaseDataArray.Sort([](const FSpecialEventTODMSubphaseData& A, const FSpecialEventTODMSubphaseData& B)
		{
			return A.PhaseTime <= B.PhaseTime;
		});

		SubphaseIndexInProgress = 0;
		if (bDebug)
		{
			MARK_PROPERTY_DIRTY_FROM_NAME(AFortAthenaMutator_SpecialEventTODM, SubphaseIndexInProgress, this);
		}

		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: Start %s"), ANSI_TO_TCHAR(__FUNCTION__), *GetSubphaseString(PhaseIndex, SubphaseIndexInProgress));

		StartSubphaseTimer(PhaseIndex, SubphaseIndexInProgress);
	}
}

void AFortAthenaMutator_SpecialEventTODM::SkipPhase(bool bPhaseAlreadyInProgress)
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s bPhaseAlreadyInProgress [%s]"), ANSI_TO_TCHAR(__FUNCTION__), *GetSubphaseString(INDEX_NONE, SubphaseIndexInProgress), *LexToString(bPhaseAlreadyInProgress));

	UWorld* World = GetWorld();
	if (!ensure(World) || !ensure(PhaseIndexInProgress >= 0))
	{
		return;
	}

	FSpecialEventTODMPhaseData* PhaseData = GetPhaseData(PhaseIndexInProgress);
	if (PhaseData && PhaseData->SubphaseDataArray.Num() != 0)
	{
		const int32 NumSubphases = PhaseData->SubphaseDataArray.Num();
		for (SubphaseIndexInProgress = FMath::Max(SubphaseIndexInProgress, 0); SubphaseIndexInProgress < NumSubphases; ++SubphaseIndexInProgress)
		{
			if (World->GetTimerManager().IsTimerActive(SubphaseTimerHandle))
			{
				const float TimerRemaining = World->GetTimerManager().GetTimerRemaining(SubphaseTimerHandle);
				World->GetTimerManager().ClearTimer(SubphaseTimerHandle);

				UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: Advancing TODM by TimerRemaining [%f] for %s"), ANSI_TO_TCHAR(__FUNCTION__), TimerRemaining, *GetSubphaseString(INDEX_NONE, SubphaseIndexInProgress));

				ModifyTODMTime(TimerRemaining);
			}

			ModifyTODM();

			if (SubphaseIndexInProgress < NumSubphases - 1)
			{
				StartSubphaseTimer(PhaseIndexInProgress, SubphaseIndexInProgress + 1);
			}
		}
	}
	else if (!bPhaseAlreadyInProgress)
	{
		const float PhaseDuration = GetPhaseDuration(static_cast<float>(PhaseIndexInProgress));

		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: Advancing TODM by PhaseDuration [%f] for %s"), ANSI_TO_TCHAR(__FUNCTION__), PhaseDuration, *GetPhaseString());

		ModifyTODMTime(PhaseDuration);
	}

	SubphaseIndexInProgress = INDEX_NONE;
	if (bDebug)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortAthenaMutator_SpecialEventTODM, SubphaseIndexInProgress, this);
	}

	UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: Done with %s"), ANSI_TO_TCHAR(__FUNCTION__), *GetPhaseString());
}

void AFortAthenaMutator_SpecialEventTODM::StartSubphaseTimer(int32 PhaseIndex, int32 SubphaseIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!ensure(SubphaseIndex >= 0))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!ensure(World))
	{
		return;
	}

	const FSpecialEventTODMPhaseData* PhaseData = GetPhaseData(PhaseIndex);
	if (!ensure(PhaseData) || !ensure(SubphaseIndex < PhaseData->SubphaseDataArray.Num()))
	{
		return;
	}

	const float PreSubphaseTime = GetPreSubphaseTime(static_cast<float>(PhaseIndex), static_cast<float>(SubphaseIndex));

	UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s PreSubphaseTime [%f]"), ANSI_TO_TCHAR(__FUNCTION__), *GetSubphaseString(PhaseIndex, SubphaseIndex), PreSubphaseTime);

	World->GetTimerManager().SetTimer(SubphaseTimerHandle, this, &AFortAthenaMutator_SpecialEventTODM::SubphaseTimerCallback, PreSubphaseTime, false);
}

void AFortAthenaMutator_SpecialEventTODM::SubphaseTimerCallback()
{
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s"), ANSI_TO_TCHAR(__FUNCTION__), *GetSubphaseString(INDEX_NONE, SubphaseIndexInProgress));

	ModifyTODM();

	++SubphaseIndexInProgress;
	if (bDebug)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortAthenaMutator_SpecialEventTODM, SubphaseIndexInProgress, this);
	}

	const FSpecialEventTODMPhaseData* PhaseData = GetPhaseData(PhaseIndexInProgress);
	if (ensure(PhaseData))
	{
		if (SubphaseIndexInProgress < PhaseData->SubphaseDataArray.Num())
		{
			StartSubphaseTimer(PhaseIndexInProgress, SubphaseIndexInProgress);
		}
	}
}

void AFortAthenaMutator_SpecialEventTODM::ModifyTODM()
{
	if (!HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!ensure(World))
	{
		return;
	}

	if (World->bIsTearingDown)
	{
		return;
	}

	const FSpecialEventTODMSubphaseData* SubphaseData = GetSubphaseData(PhaseIndexInProgress, SubphaseIndexInProgress);
	if (!ensure(SubphaseData))
	{
		return;
	}

	TScriptInterface<IFortTimeOfDayManagerInterface> OldSpawnedTODM = SpawnedTODM;
	TScriptInterface<IFortTimeOfDayManagerInterface> GameStateTODM = GetGameStateTODM();
	TScriptInterface<IFortTimeOfDayManagerInterface> NewGameStateTODM;
	TArray<TScriptInterface<IFortTimeOfDayManagerInterface>> TODMsToDestroy;

	UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s PhaseTime [%f] ModifyType [%s] GameStateTODM [%s] SpawnedTODM [%s]"), ANSI_TO_TCHAR(__FUNCTION__), *GetSubphaseString(INDEX_NONE, SubphaseIndexInProgress), SubphaseData->PhaseTime, *UEnum::GetDisplayValueAsText(SubphaseData->ModifyType).ToString(), *GetNameSafe(GameStateTODM.GetObject()), *GetNameSafe(OldSpawnedTODM.GetObject()));

	switch (SubphaseData->ModifyType)
	{
	case ESpecialEventTODMModifyType::Keep:
		NewGameStateTODM = GameStateTODM;
		break;

	case ESpecialEventTODMModifyType::Hide:
	case ESpecialEventTODMModifyType::Show:
		if (GameStateTODM)
		{
			NewGameStateTODM = GameStateTODM;
			GameStateTODM->SetTimeOfDayManagerVisibility(SubphaseData->ModifyType == ESpecialEventTODMModifyType::Show);
		}
		break;

	case ESpecialEventTODMModifyType::Spawn:
		if (!SubphaseData->SpawnClass)
		{
			UE_LOG(LogFortMutatorSpecialEventTODM, Error, TEXT("%s: No SpawnClass.  No modification performed."), ANSI_TO_TCHAR(__FUNCTION__));
		}
		else if (!SubphaseData->SpawnClass->ImplementsInterface(UFortTimeOfDayManagerInterface::StaticClass()))
		{
			UE_LOG(LogFortMutatorSpecialEventTODM, Error, TEXT("%s: PhaseDataArray[%d].SubphaseData[%d].SpawnClass [%s] does NOT implement UFortTimeOfDayManagerInterface"), ANSI_TO_TCHAR(__FUNCTION__), PhaseIndexInProgress, SubphaseIndexInProgress, *GetNameSafe(SubphaseData->SpawnClass));
		}
		else
		{
			UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: spawning [%s] to replace current"), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(SubphaseData->SpawnClass));

			FActorSpawnParameters SpawnParameters;
			SpawnParameters.ObjectFlags |= RF_Transient;
			SpawnedTODM = TScriptInterface<IFortTimeOfDayManagerInterface>(World->SpawnActor(SubphaseData->SpawnClass, nullptr, nullptr, SpawnParameters));
			if (bDebug)
			{
				MARK_PROPERTY_DIRTY_FROM_NAME(AFortAthenaMutator_SpecialEventTODM, SpawnedTODM, this);
			}

			NewGameStateTODM = SpawnedTODM;

			if (ensure(SpawnedTODM))
			{
				ensure(GetGameStateTODM() == SpawnedTODM);
				SpawnedTODM->SetTimeOfDayManagerVisibility(true);
			}
		}
		break;

	case ESpecialEventTODMModifyType::Persistent:
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> PersistentTODM = GetPersistentTODM(true);

		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: restoring persistent [%s]"), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(PersistentTODM.GetObject()));

		if (PersistentTODM)
		{
			NewGameStateTODM = PersistentTODM;
			PersistentTODM->SetTimeOfDayManagerVisibility(true);
		}

		AFortGameStateBase* GameState = World->GetGameState<AFortGameStateBase>();
		if (ensure(GameState))
		{
			GameState->SetTimeOfDayManager(PersistentTODM);
		}

		ensure(GetGameStateTODM() == PersistentTODM);
		break;
	}

	case ESpecialEventTODMModifyType::Destroy:
		if (GameStateTODM)
		{
			UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: Destroy [%s]"), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(GameStateTODM.GetObject()));
			TODMsToDestroy.Add(GameStateTODM);
		}
		break;

	case ESpecialEventTODMModifyType::DestroyAll:
	case ESpecialEventTODMModifyType::DestroyAllButGameState:
		ForEachTimeOfDayManager(World, [&SubphaseData, this, &TODMsToDestroy](TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager)
		{
			if (SubphaseData->ModifyType == ESpecialEventTODMModifyType::DestroyAll || TimeOfDayManager != GetGameStateTODM())
			{
				UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s [%s]"), ANSI_TO_TCHAR(__FUNCTION__), *UEnum::GetDisplayValueAsText(SubphaseData->ModifyType).ToString(), *GetNameSafe(TimeOfDayManager.GetObject()));
				TODMsToDestroy.Add(TimeOfDayManager);
			}
		});

		if (!TODMsToDestroy.Contains(GameStateTODM))
		{
			NewGameStateTODM = GameStateTODM;
		}
		break;

	default:
		break;
	}

	if (OldSpawnedTODM && OldSpawnedTODM != NewGameStateTODM)
	{
		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: destroying old spawned TODM [%s] that is no longer in use"), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(OldSpawnedTODM.GetObject()));
		TODMsToDestroy.Add(OldSpawnedTODM);
	}

	for (TScriptInterface<IFortTimeOfDayManagerInterface> TODMToDestroy : TODMsToDestroy)
	{
		if (AActor* TODMActor = Cast<AActor>(TODMToDestroy.GetObject()))
		{
			if (GameStateTODM == TODMToDestroy)
			{
				GameStateTODM = nullptr;
			}

			if (OldSpawnedTODM == TODMToDestroy)
			{
				OldSpawnedTODM = nullptr;
			}

			if (SpawnedTODM == TODMToDestroy)
			{
				SpawnedTODM = nullptr;
				if (bDebug)
				{
					MARK_PROPERTY_DIRTY_FROM_NAME(AFortAthenaMutator_SpecialEventTODM, SpawnedTODM, this);
				}
			}

			World->DestroyActor(TODMActor);
		}
	}

	if (GameStateTODM && GameStateTODM != NewGameStateTODM)
	{
		GameStateTODM->SetTimeOfDayManagerVisibility(false);
	}

	if (NewGameStateTODM)
	{
		const float OldTimeOfDay = NewGameStateTODM->GetTimeOfDay();
		if (SubphaseData->TimeOfDay >= 0.0f)
		{
			NewGameStateTODM->SetTimeOfDay(FMath::Fmod(SubphaseData->TimeOfDay, 24.0f));
		}

		const float OldTimeOfDaySpeed = NewGameStateTODM->GetTimeOfDaySpeed();
		if (SubphaseData->SpeedFactor >= 0.0f)
		{
			NewGameStateTODM->SetTimeOfDaySpeedFactor(SubphaseData->SpeedFactor);
		}

		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: TimeOfDay [%f] -> [%f], Speed [%f] -> [%f]"), ANSI_TO_TCHAR(__FUNCTION__), OldTimeOfDay, NewGameStateTODM->GetTimeOfDay(), OldTimeOfDaySpeed, NewGameStateTODM->GetTimeOfDaySpeed());
	}
}

void AFortAthenaMutator_SpecialEventTODM::ModifyTODMTime(float SkipTime)
{
	if (HasAuthority() && SkipTime > 0.0f)
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> GameStateTODM = GetGameStateTODM();

		UE_LOG(LogFortMutatorSpecialEventTODM, Log, TEXT("%s: %s TODM [%s] SkipTime [%f]"), ANSI_TO_TCHAR(__FUNCTION__), *GetSubphaseString(INDEX_NONE, SubphaseIndexInProgress), *GetNameSafe(GameStateTODM.GetObject()), SkipTime);

		if (GameStateTODM)
		{
			const float TimeOfDay = GameStateTODM->GetTimeOfDay();
			const float TimeOfDaySpeed = GameStateTODM->GetTimeOfDaySpeed();
			const float SkipHours = FTimespan::FromSeconds(FMath::Max(SkipTime, 0.0f) * TimeOfDaySpeed).GetTotalHours();
			GameStateTODM->SetTimeOfDay(FMath::Fmod(TimeOfDay + SkipHours, 24.0f));
		}
	}
}

FString AFortAthenaMutator_SpecialEventTODM::GetPhaseString(int32 PhaseIndex) const
{
	if (PhaseIndex < 0)
	{
		PhaseIndex = PhaseIndexInProgress;
	}

	const FPhaseInfo* PhaseInfo = SpecialEventScript && SpecialEventScript->PhaseInfoArray.IsValidIndex(PhaseIndex) ? &SpecialEventScript->PhaseInfoArray[PhaseIndex] : nullptr;
	return FString::Printf(TEXT("Phase [%d][%s]"), PhaseIndex, *(PhaseInfo ? PhaseInfo->PhaseTag : FGameplayTag::EmptyTag).ToString());
}

FString AFortAthenaMutator_SpecialEventTODM::GetSubphaseString(int32 PhaseIndex, int32 SubphaseIndex) const
{
	return FString::Printf(TEXT("%s Subphase [%d]"), *GetPhaseString(PhaseIndex), SubphaseIndex);
}

FSpecialEventTODMPhaseData* AFortAthenaMutator_SpecialEventTODM::GetPhaseData(int32 PhaseIndex)
{
	return PhaseDataArray.FindByPredicate([PhaseIndex](const FSpecialEventTODMPhaseData& PhaseData)
	{
		return PhaseIndex >= 0 && PhaseIndex == PhaseData.PhaseIndex;
	});
}

FSpecialEventTODMSubphaseData* AFortAthenaMutator_SpecialEventTODM::GetSubphaseData(int32 PhaseIndex, int32 SubphaseIndex)
{
	FSpecialEventTODMPhaseData* PhaseData = GetPhaseData(PhaseIndex);
	return PhaseData && PhaseData->SubphaseDataArray.IsValidIndex(SubphaseIndex) ? &PhaseData->SubphaseDataArray[SubphaseIndex] : nullptr;
}

float AFortAthenaMutator_SpecialEventTODM::GetPhaseDuration(float PhaseIndex) const
{
	const FPhaseInfo* PhaseInfo = SpecialEventScript && SpecialEventScript->PhaseInfoArray.IsValidIndex(static_cast<int32>(PhaseIndex)) ? &SpecialEventScript->PhaseInfoArray[static_cast<int32>(PhaseIndex)] : nullptr;
	if (ensure(PhaseInfo))
	{
		return FMath::Max(PhaseInfo->PhaseDuration, 0.0f);
	}
	return 0.0f;
}

float AFortAthenaMutator_SpecialEventTODM::GetPreSubphaseTime(float PhaseIndex, float SubphaseIndex)
{
	float PreSubphaseTime = 0.0f;

	const FSpecialEventTODMSubphaseData* SubphaseData = GetSubphaseData(static_cast<int32>(PhaseIndex), static_cast<int32>(SubphaseIndex));
	if (ensure(SubphaseData))
	{
		PreSubphaseTime = SubphaseData->PhaseTime;
		if (const FSpecialEventTODMSubphaseData* PreviousSubphaseData = GetSubphaseData(static_cast<int32>(PhaseIndex), static_cast<int32>(SubphaseIndex - 1)))
		{
			PreSubphaseTime -= PreviousSubphaseData->PhaseTime;
		}
	}

	return FMath::Max(PreSubphaseTime, 0.0f);
}

TScriptInterface<IFortTimeOfDayManagerInterface> AFortAthenaMutator_SpecialEventTODM::GetGameStateTODM() const
{
	UWorld* World = GetWorld();
	AFortGameStateBase* GameState = ensure(World) ? World->GetGameState<AFortGameStateBase>() : nullptr;
	if (ensure(GameState))
	{
		return GameState->GetTimeOfDayManager();
	}
	return nullptr;
}

TScriptInterface<IFortTimeOfDayManagerInterface> AFortAthenaMutator_SpecialEventTODM::GetPersistentTODM(bool bLogWarnings) const
{
	UWorld* World = GetWorld();
	ULevel* PersistentLevel = ensure(World) ? World->PersistentLevel.Get() : nullptr;
	if (PersistentLevel == nullptr)
	{
		if (bLogWarnings)
		{
			UE_LOG(LogFortMutatorSpecialEventTODM, Warning, TEXT("%s: World->PersistentLevel is null"), ANSI_TO_TCHAR(__FUNCTION__));
		}
		return nullptr;
	}

	TScriptInterface<IFortTimeOfDayManagerInterface> PersistentTODM;
	int32 NumTODMs = 0;
	FString TODMNames;
	for (AActor* Actor : PersistentLevel->Actors)
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> TODM(Actor);
		if (TODM && TODM != SpawnedTODM)
		{
			if (bLogWarnings)
			{
				++NumTODMs;
				TODMNames.Appendf(TEXT("[%s] "), *Actor->GetName());
			}

			if (!PersistentTODM)
			{
				PersistentTODM = TODM;
				if (!bLogWarnings)
				{
					break;
				}
			}
		}
	}

	if (bLogWarnings && NumTODMs > 1)
	{
		UPackage* LevelPackage = PersistentLevel->GetPackage();
		const FString LevelName = LevelPackage ? LevelPackage->GetName() : PersistentLevel->GetName();
		UE_LOG(LogFortMutatorSpecialEventTODM, Warning, TEXT("%s: PersistentLevel [%s] contains [%d] TODMs.  Returning the first one [%s].  TODMs: %s"), ANSI_TO_TCHAR(__FUNCTION__), *LevelName, NumTODMs, *GetNameSafe(PersistentTODM.GetObject()), *TODMNames);
	}

	return PersistentTODM;
}

void UFortCheatManager_SpecialEventTODM::SpecialEventTODM_ToggleDebug()
{
}
