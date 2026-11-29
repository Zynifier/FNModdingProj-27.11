// Copyright Epic Games, Inc. All Rights Reserved.

#include "Sound/FortAmbientAudioController.h"
#include "AmbientAudioSubsystem.h"
#include "Engine/World.h"
#include "FortKismetLibrary.h"
#include "FortTimeOfDayManagerInterface.h"
#include "Player/FortPlayerController.h"
#include "TimeOfDay/FortDayPhase.h"

UFortAmbientAudioController::UFortAmbientAudioController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PlayerController = nullptr;
	PrimaryComponentTick.bCanEverTick = true;
	PauseFadeTime = 1.0f;
	CachedDayPhase = EFortDayPhase::Morning;
	bRegisteringForDayPhaseChange = false;
	InitializeCount = 0;
}

void UFortAmbientAudioController::BeginPlay()
{
	Super::BeginPlay();

	bRegisteringForDayPhaseChange = true;
	PlayerController = CastChecked<AFortPlayerController>(GetOwner());

	FDayNightPhaseChangeBlueprintEventSignature DayPhaseChangedDelegate;
	DayPhaseChangedDelegate.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(UFortAmbientAudioController, OnDayPhaseChanged));

	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(GetOwner());
	if (TimeOfDayManager)
	{
		IFortTimeOfDayManagerInterface::GetPhaseAsTag(CachedDayPhase, DayPhaseTag);
		TimeOfDayManager->AddDayPhaseChangedDelegate(DayPhaseChangedDelegate, true);
	}

	bRegisteringForDayPhaseChange = false;
}

UFortAmbientAudioController* UFortAmbientAudioController::GetAmbientAudioControllerFromContext(UObject* WorldContextObject)
{
	return nullptr;
}

void UFortAmbientAudioController::OnDayPhaseChanged(EFortDayPhase CurrentDayPhase, EFortDayPhase PreviousDayPhase, bool bAtCreation)
{
	if (UWorld* World = GetWorld())
	{
		if (UAmbientAudioSubsystem* AmbientAudioSubsystem = World->GetSubsystem<UAmbientAudioSubsystem>())
		{
			AmbientAudioSubsystem->RemoveGameplayTag(DayPhaseTag);
			IFortTimeOfDayManagerInterface::GetPhaseAsTag(CurrentDayPhase, DayPhaseTag);
			AmbientAudioSubsystem->AddGameplayTag(DayPhaseTag);
			CachedDayPhase = CurrentDayPhase;
		}
	}
}
