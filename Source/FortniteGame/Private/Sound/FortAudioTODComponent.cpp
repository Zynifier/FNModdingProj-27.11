// Copyright Epic Games, Inc. All Rights Reserved.

#include "Sound/FortAudioTODComponent.h"
#include "AmbientAudioSubsystem.h"
#include "AudioGameplayLogs.h"
#include "Engine/World.h"
#include "FortGameState.h"

void UFortAudioTODComponent::BeginPlay()
{
	UE_LOG(AudioGameplayLog, VeryVerbose, TEXT("%s"), ANSI_TO_TCHAR(__FUNCTION__));

	Super::BeginPlay();

	if (AFortGameState* FortGameState = Cast<AFortGameState>(GetOwner()))
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> GameStateTimeOfDayManager = FortGameState->GetTimeOfDayManager();
		if (GameStateTimeOfDayManager)
		{
			SetTimeOfDayManager(GameStateTimeOfDayManager);
		}

		TimeOfDayManagerUpdatedHandle = FortGameState->OnTimeOfDayManagerChanged.AddUObject(this, &UFortAudioTODComponent::OnTimeOfDayManagerUpdated);
	}
}

void UFortAudioTODComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UE_LOG(AudioGameplayLog, VeryVerbose, TEXT("%s"), ANSI_TO_TCHAR(__FUNCTION__));

	if (AFortGameState* FortGameState = Cast<AFortGameState>(GetOwner()))
	{
		if (TimeOfDayManagerUpdatedHandle.IsValid())
		{
			FortGameState->OnTimeOfDayManagerChanged.Remove(TimeOfDayManagerUpdatedHandle);
		}
		TimeOfDayManagerUpdatedHandle.Reset();
	}

	SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface>());

	Super::EndPlay(EndPlayReason);
}

void UFortAudioTODComponent::OnDayPhaseChanged(EFortDayPhase CurrentDayPhase, EFortDayPhase PreviousDayPhase, bool bAtCreation)
{
	if (UWorld* World = GetWorld())
	{
		if (UAmbientAudioSubsystem* AmbientAudioSubsystem = World->GetSubsystem<UAmbientAudioSubsystem>())
		{
			AmbientAudioSubsystem->RemoveGameplayTag(DayPhaseTag);
			IFortTimeOfDayManagerInterface::GetPhaseAsTag(CurrentDayPhase, DayPhaseTag);
			AmbientAudioSubsystem->AddGameplayTag(DayPhaseTag);
		}
	}
}

void UFortAudioTODComponent::OnTimeOfDayManagerUpdated(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager)
{
	UE_LOG(AudioGameplayLog, VeryVerbose, TEXT("TimeOfDayManager Updated from GameState"));

	SetTimeOfDayManager(NewTimeOfDayManager);
}

void UFortAudioTODComponent::SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager)
{
	IFortTimeOfDayManagerInterface* PreviousTimeOfDayManager = TimeOfDayManager.Get();
	if (PreviousTimeOfDayManager != NewTimeOfDayManager.GetInterface())
	{
		if (PreviousTimeOfDayManager)
		{
			UE_LOG(AudioGameplayLog, Verbose, TEXT("%s: Unbinding from previous TOD Manager"), ANSI_TO_TCHAR(__FUNCTION__));
			PreviousTimeOfDayManager->RemoveDayPhaseChangedDelegate(this);
		}

		TimeOfDayManager = NewTimeOfDayManager;

		if (NewTimeOfDayManager)
		{
			UE_LOG(AudioGameplayLog, Verbose, TEXT("%s: Binding to new TOD Manager"), ANSI_TO_TCHAR(__FUNCTION__));

			FDayNightPhaseChangeBlueprintEventSignature DayPhaseChangedDelegate;
			DayPhaseChangedDelegate.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(UFortAudioTODComponent, OnDayPhaseChanged));
			NewTimeOfDayManager->AddDayPhaseChangedDelegate(DayPhaseChangedDelegate, true);
		}
	}
}
