// Copyright Epic Games, Inc. All Rights Reserved.

#include "Async/FortAsyncAction_TimeOfDayManagerReady.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "GameFramework/Actor.h"
#include "FortGameStateBase.h"
#include "FortTimeOfDayManagerInterface.h"

void UFortAsyncAction_TimeOfDayManagerReady::Activate()
{
	if (UWorld* World = WorldPtr.Get())
	{
		if (AFortGameStateBase* GameState = World->GetGameState<AFortGameStateBase>())
		{
			const TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = GameState->GetTimeOfDayManager();
			if (TimeOfDayManager)
			{
				const TWeakObjectPtr<AActor> WeakTimeOfDayManager = Cast<AActor>(TimeOfDayManager.GetObject());
				World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UFortAsyncAction_TimeOfDayManagerReady::NotifyTimeOfDayManagerReady, WeakTimeOfDayManager));
			}
			else
			{
				GameState->OnTimeOfDayManagerChanged.AddUObject(this, &UFortAsyncAction_TimeOfDayManagerReady::HandleTimeOfDayManagerSet);
			}
		}
		else
		{
			World->GameStateSetEvent.AddUObject(this, &UFortAsyncAction_TimeOfDayManagerReady::HandleGameStateSet);
		}
	}
	else
	{
		SetReadyToDestroy();
	}
}

UFortAsyncAction_TimeOfDayManagerReady* UFortAsyncAction_TimeOfDayManagerReady::GetTimeOfDayManagerReady(UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (World == nullptr)
	{
		return nullptr;
	}

	UFortAsyncAction_TimeOfDayManagerReady* Action = NewObject<UFortAsyncAction_TimeOfDayManagerReady>();
	Action->WorldPtr = World;
	return Action;
}

void UFortAsyncAction_TimeOfDayManagerReady::HandleGameStateSet(AGameStateBase* GameState)
{
	if (UWorld* World = WorldPtr.Get())
	{
		World->GameStateSetEvent.RemoveAll(this);

		if (AFortGameStateBase* FortGameState = Cast<AFortGameStateBase>(GameState))
		{
			const TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = FortGameState->GetTimeOfDayManager();
			if (TimeOfDayManager)
			{
				const TWeakObjectPtr<AActor> WeakTimeOfDayManager = Cast<AActor>(TimeOfDayManager.GetObject());
				World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UFortAsyncAction_TimeOfDayManagerReady::NotifyTimeOfDayManagerReady, WeakTimeOfDayManager));
			}
			else
			{
				FortGameState->OnTimeOfDayManagerChanged.AddUObject(this, &UFortAsyncAction_TimeOfDayManagerReady::HandleTimeOfDayManagerSet);
			}
			return;
		}
	}

	SetReadyToDestroy();
}

void UFortAsyncAction_TimeOfDayManagerReady::HandleTimeOfDayManagerSet(TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager)
{
	if (UWorld* World = WorldPtr.Get())
	{
		if (AFortGameStateBase* GameState = World->GetGameState<AFortGameStateBase>())
		{
			GameState->OnTimeOfDayManagerChanged.RemoveAll(this);
		}
	}

	if (IsValid(TimeOfDayManager.GetObject()))
	{
		OnReady.Broadcast(TimeOfDayManager);
	}

	SetReadyToDestroy();
}

void UFortAsyncAction_TimeOfDayManagerReady::NotifyTimeOfDayManagerReady(TWeakObjectPtr<AActor> WeakTimeOfDayManager)
{
	const TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager(WeakTimeOfDayManager.Get());
	if (TimeOfDayManager && IsValid(TimeOfDayManager.GetObject()))
	{
		OnReady.Broadcast(TimeOfDayManager);
	}

	SetReadyToDestroy();
}
