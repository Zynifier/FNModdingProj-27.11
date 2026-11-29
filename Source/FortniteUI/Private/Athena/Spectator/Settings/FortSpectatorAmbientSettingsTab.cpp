// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/Spectator/Settings/FortSpectatorAmbientSettingsTab.h"
#include "FortKismetLibrary.h"
#include "FortTimeOfDayManagerInterface.h"
#include "Replay/FortReplaySpectator.h"

float UFortSpectatorAmbientSettingsTab::GetCurrentTimeOfDay() const
{
	if (AFortReplaySpectator* ReplaySpectator = Cast<AFortReplaySpectator>(GetOwningPlayer()))
	{
		return ReplaySpectator->GetCurrentTimeOfDay();
	}

	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(GetWorld());
	if (TimeOfDayManager && TimeOfDayManager->IsVisible())
	{
		return TimeOfDayManager->GetTimeOfDay();
	}
	return -1.0f;
}

void UFortSpectatorAmbientSettingsTab::HandleTimeOfDayPausedChanged(bool bPaused)
{
	if (bTimeOfDayPaused != bPaused)
	{
		bTimeOfDayPaused = bPaused;
		OnTimeOfDayPauseChanged(bPaused);
	}
}

bool UFortSpectatorAmbientSettingsTab::IsGeneralTimeOfDayManagerActive() const
{
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(GetWorld());
	if (TimeOfDayManager)
	{
		return TimeOfDayManager->IsVisible();
	}
	return false;
}

void UFortSpectatorAmbientSettingsTab::NativeConstruct()
{
	Super::NativeConstruct();

	if (AFortReplaySpectator* ReplaySpectator = Cast<AFortReplaySpectator>(GetOwningPlayer()))
	{
		ReplaySpectator->OnTimeOfDayPausedChanged.AddUObject(this, &UFortSpectatorAmbientSettingsTab::HandleTimeOfDayPausedChanged);
	}
}

void UFortSpectatorAmbientSettingsTab::NativeDestruct()
{
	Super::NativeDestruct();

	if (AFortReplaySpectator* ReplaySpectator = Cast<AFortReplaySpectator>(GetOwningPlayer()))
	{
		ReplaySpectator->OnTimeOfDayPausedChanged.RemoveAll(this);
	}
}

void UFortSpectatorAmbientSettingsTab::SetTimeOfDay(float TimeOfDay)
{
	GetCurrentTimeOfDay();

	if (AFortReplaySpectator* ReplaySpectator = Cast<AFortReplaySpectator>(GetOwningPlayer()))
	{
		ReplaySpectator->SetOverrideTimeOfDay(true, TimeOfDay, true, bTimeOfDayPaused ? 0.0f : 1.0f);
	}
}

void UFortSpectatorAmbientSettingsTab::SetTimeOfDayPaused(bool bPaused)
{
	if (AFortReplaySpectator* ReplaySpectator = Cast<AFortReplaySpectator>(GetOwningPlayer()))
	{
		const float TimeOfDaySpeed = bPaused ? 0.0f : 1.0f;
		TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = ReplaySpectator->GetActiveTimeOfDayManager();
		if (TimeOfDayManager)
		{
			ReplaySpectator->SetOverrideTimeOfDay(true, TimeOfDayManager->GetTimeOfDay(), true, TimeOfDaySpeed);
		}
	}
}
