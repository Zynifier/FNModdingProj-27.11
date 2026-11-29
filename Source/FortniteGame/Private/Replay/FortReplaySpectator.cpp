// Copyright Epic Games, Inc. All Rights Reserved.

#include "Replay/FortReplaySpectator.h"
#include "FortKismetLibrary.h"
#include "FortTimeOfDayManagerInterface.h"
#include "GameFramework/SpectatorPawn.h"
#include "Pawns/FortPlayerPawn.h"
#include "Player/FortPlayerState.h"

static float ReplayTimeOfDayFastForwardRate = 180.0f;
static float ReplayTimeOfDayFastForwardDuration = 1.0f;

bool AFortReplaySpectator::AreReplayGameHighlightsAvailable() const
{
	return false;
}

TScriptInterface<IFortTimeOfDayManagerInterface> AFortReplaySpectator::GetActiveTimeOfDayManager() const
{
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(GetSpectatorPawn());
	if (!TimeOfDayManager || !TimeOfDayManager->IsVisible())
	{
		if (AFortPlayerState* FollowedPlayerState = GetFollowedPlayer())
		{
			if (AFortPlayerPawn* FollowedPawn = FollowedPlayerState->GetCurrentPawn())
			{
				TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(FollowedPawn);
			}
		}
	}
	return TimeOfDayManager;
}

float AFortReplaySpectator::GetCurrentTimeOfDay() const
{
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = GetActiveTimeOfDayManager();
	if (TimeOfDayManager && TimeOfDayManager->IsVisible())
	{
		return TimeOfDayManager->GetTimeOfDay();
	}
	return -1.0f;
}

UFortReplaySequenceComponent* AFortReplaySpectator::GetSequencerComponent() const
{
	return nullptr;
}

bool AFortReplaySpectator::HasPermissionToViewHighlights() const
{
	return false;
}

void AFortReplaySpectator::OnDemoScrubComplete(bool bWasSuccessful)
{
}

void AFortReplaySpectator::OnPawnForReplayRelevancyChanged(AFortPawn* NewRelevancyPawn)
{
}

void AFortReplaySpectator::OnPlayerStatePlacementChanged(AFortPlayerStateAthena* Sender, int32 InPlace)
{
}

void AFortReplaySpectator::OnReplayExtractionPreScrubComplete(bool bWasSuccessful)
{
}

void AFortReplaySpectator::OnScrubComplete(bool bWasSuccessful)
{
}

void AFortReplaySpectator::OnShotStartGotoTimeComplete(bool bWasSuccessful)
{
}

void AFortReplaySpectator::PlayThroughHightlightReel(const FHighlightReel& Highlights)
{
}

void AFortReplaySpectator::SequencerLoadAndPlayFile(const FString& SequenceFileName)
{
}

void AFortReplaySpectator::SetAllowTimeDilation(bool bAllow)
{
}

void AFortReplaySpectator::SetCloudAltitudes(float NewCloudAltitude)
{
}

bool AFortReplaySpectator::SetOverrideTimeOfDay(bool bOverride, float Time, bool bImmediate, float Speed)
{
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = GetActiveTimeOfDayManager();
	if (!TimeOfDayManager)
	{
		return false;
	}

	const float CurrentTimeOfDay = TimeOfDayManager->GetTimeOfDay();
	if (bOverride)
	{
		if (Time != CurrentTimeOfDay)
		{
			TimeOfDayOverrideOffset += Time - CurrentTimeOfDay;
		}

		TimeOfDayManager->SetIsLocalTimeOfDayManager(true);

		if (bImmediate)
		{
			TimeOfDayManager->SetTimeOfDay(Time);
			SetTimeOfDaySpeed(Speed);
		}
		else
		{
			const float TimeToFastForward = FMath::Fmod(Time + 24.0f - TimeOfDayManager->GetTimeOfDay(), 24.0f);
			TimeOfDayManager->FastForwardToTime(Time, ReplayTimeOfDayFastForwardRate * TimeToFastForward / ReplayTimeOfDayFastForwardDuration, 0.0f);
		}

		bTimeOfDayOverridden = true;
		OverriddenTimeOfDaySpeed = Speed;
		OverriddenTimeOfDay = Time;
		OverriddenTODManager = TimeOfDayManager;
		OverriddenTODManager->UpdateLighting(0.0f);
		return true;
	}

	float RestoredTimeOfDay = CurrentTimeOfDay - TimeOfDayOverrideOffset;
	while (RestoredTimeOfDay < 0.0f)
	{
		RestoredTimeOfDay += 24.0f;
	}
	while (RestoredTimeOfDay > 24.0f)
	{
		RestoredTimeOfDay -= 24.0f;
	}

	TimeOfDayManager->SetTimeOfDay(RestoredTimeOfDay);
	SetTimeOfDaySpeed(1.0f);

	bTimeOfDayOverridden = false;
	TimeOfDayManager->SetIsLocalTimeOfDayManager(false);
	OverriddenTODManager = nullptr;
	TimeOfDayOverrideOffset = 0.0f;
	TimeOfDayManager->UpdateLighting(0.0f);
	return true;
}

bool AFortReplaySpectator::SetTimeOfDaySpeed(float Speed)
{
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(this);
	if (!TimeOfDayManager)
	{
		return false;
	}

	TimeOfDayManager->SetTimeOfDaySpeedFactor(Speed);

	const bool bWasTimeOfDayPaused = bTimeOfDayPaused;
	bTimeOfDayPaused = Speed == 0.0f;
	if (bWasTimeOfDayPaused != bTimeOfDayPaused)
	{
		OnTimeOfDayPausedChanged.Broadcast(bTimeOfDayPaused);
	}
	return true;
}

bool AFortReplaySpectator::ShouldSetupUIForRecording() const
{
	return false;
}

void AFortReplaySpectator::SkipToNextSequencerShot() const
{
}

void AFortReplaySpectator::SkipToSequencerShot(int32 ShotIndex) const
{
}
