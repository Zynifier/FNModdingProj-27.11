// Copyright Epic Games, Inc. All Rights Reserved.

#include "Async/FortAsyncAction_WaitForTimeOfDayManagerUpdated.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/Script.h"
#include "GameFramework/Actor.h"
#include "FortGameStateBase.h"
#include "FortKismetLibrary.h"
#include "FortVolumeTimeOfDayComponent.h"
#include "FortWorldSettings.h"
#include "Building/FortSpatialGameplayInterface.h"
#include "Minigame/FortMinigame.h"
#if WITH_EDITOR
#include "Editor.h"
#include "EditorUtilitySubsystem.h"
#endif

static int32 WaitForTimeOfDayManagerUpdatedMaxVolumeTestCount = 50;
static FAutoConsoleVariableRef CVarWaitForTimeOfDayManagerUpdatedMaxVolumeTestCount(
	TEXT("WaitForTimeOfDayManagerUpdated.MaxVolumeTestCount"),
	WaitForTimeOfDayManagerUpdatedMaxVolumeTestCount,
	TEXT("Maximum amount of times we should test if the minigame has a valid volume before failing."),
	ECVF_Default);

static float WaitForTimeOfDayManagerUpdatedVolumeWaitDelay = 0.1f;
static FAutoConsoleVariableRef CVarWaitForTimeOfDayManagerUpdatedVolumeWaitDelay(
	TEXT("WaitForTimeOfDayManagerUpdated.VolumeWaitDelay"),
	WaitForTimeOfDayManagerUpdatedVolumeWaitDelay,
	TEXT("The duration of time in seconds to wait before rechecking if the volume on a minigame was replicated down"),
	ECVF_Default);

void UFortAsyncAction_WaitForTimeOfDayManagerUpdated::Activate()
{
	Super::Activate();

	UObject* ContextObject = OwningContextObject.Get();
	if (ContextObject == nullptr)
	{
		SetReadyToDestroy();
		return;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(ContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (World == nullptr || !OnUpdated.IsBound())
	{
		SetReadyToDestroy();
		return;
	}

	auto BroadcastNextTick = [this, World](TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager)
	{
		if (DelayedUpdateTimerHandle.IsValid())
		{
			ensureMsgf(false, TEXT("Delayed OnUpdated delegate already exists. Overwriting."));
			World->GetTimerManager().ClearTimer(DelayedUpdateTimerHandle);
			DelayedUpdateTimerHandle.Invalidate();
		}

		TWeakObjectPtr<UObject> WeakTimeOfDayManager = TimeOfDayManager.GetObject();
		TWeakObjectPtr<UFortAsyncAction_WaitForTimeOfDayManagerUpdated> WeakThis = this;
		DelayedUpdateTimerHandle = World->GetTimerManager().SetTimerForNextTick([this, WeakThis, WeakTimeOfDayManager]()
		{
			if (WeakThis.IsValid())
			{
				if (UObject* TimeOfDayManagerObject = WeakTimeOfDayManager.Get())
				{
					HandleTimeOfDayManagerUpdated(TScriptInterface<IFortTimeOfDayManagerInterface>(TimeOfDayManagerObject));
				}
			}
		});
	};

	if (Behavior != EFortWaitForTimeOfDayManagerUpdatedBehavior::GlobalOnly)
	{
		IFortSpatialGameplayInterface* SpatialGameplayInterface = Cast<IFortSpatialGameplayInterface>(ContextObject);
		if (AFortMinigame* Minigame = Cast<AFortMinigame>(ContextObject))
		{
			SpatialGameplayInterface = Minigame->GetSpatialGameplayInterface();
			++VolumeTestCount;
			if (SpatialGameplayInterface == nullptr && VolumeTestCount < WaitForTimeOfDayManagerUpdatedMaxVolumeTestCount)
			{
				FTimerHandle RetryTimerHandle;
				World->GetTimerManager().SetTimer(RetryTimerHandle, this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::Activate, WaitForTimeOfDayManagerUpdatedVolumeWaitDelay, false);
				if (RetryTimerHandle.IsValid())
				{
					return;
				}
			}
		}

		if (SpatialGameplayInterface)
		{
			if (AActor* SpatialGameplayActor = SpatialGameplayInterface->GetSpatialGameplayActor())
			{
				if (UFortVolumeTimeOfDayComponent* TimeOfDayComponent = SpatialGameplayActor->FindComponentByClass<UFortVolumeTimeOfDayComponent>())
				{
					SpatialGameplayActor->OnEndPlay.AddDynamic(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleOwningActorDeath);
					TimeOfDayManagerUpdatedHandle = TimeOfDayComponent->OnTimeOfDayManagerChanged.AddUObject(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleTimeOfDayManagerUpdated);
					const TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = TimeOfDayComponent->GetVolumeTimeOfDayManager();
					if (TimeOfDayManager)
					{
						BroadcastNextTick(TimeOfDayManager);
					}
					VolumeTimeOfDayComponent = TimeOfDayComponent;
					return;
				}
			}
		}
	}

	if (Behavior != EFortWaitForTimeOfDayManagerUpdatedBehavior::LocalOnly)
	{
		if (AFortGameStateBase* GameState = World->GetGameState<AFortGameStateBase>())
		{
			GameState->OnEndPlay.AddDynamic(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleOwningActorDeath);
			TimeOfDayManagerUpdatedHandle = GameState->OnTimeOfDayManagerChanged.AddUObject(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleTimeOfDayManagerUpdated);
			const TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = GameState->GetTimeOfDayManager();
			if (TimeOfDayManager)
			{
				BroadcastNextTick(TimeOfDayManager);
			}
			GameStateBase = GameState;
			return;
		}

		if (AFortWorldSettings* FortWorldSettings = Cast<AFortWorldSettings>(World->GetWorldSettings(false, true)))
		{
			FortWorldSettings->OnEndPlay.AddDynamic(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleOwningActorDeath);
			TimeOfDayManagerUpdatedHandle = FortWorldSettings->OnTimeOfDayManagerChanged.AddUObject(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleTimeOfDayManagerUpdated);
			const TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = FortWorldSettings->GetTimeOfDayManager();
			if (TimeOfDayManager)
			{
				FEditorScriptExecutionGuard ScriptGuard;
				BroadcastNextTick(TimeOfDayManager);
			}
			WorldSettings = FortWorldSettings;
			return;
		}
	}

	SetReadyToDestroy();
}

void UFortAsyncAction_WaitForTimeOfDayManagerUpdated::EndTask()
{
	SetReadyToDestroy();
}

void UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleOwningActorDeath(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	SetReadyToDestroy();
}

void UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleTimeOfDayManagerUpdated(TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager)
{
	if (!OnUpdated.IsBound())
	{
		SetReadyToDestroy();
		return;
	}

	if (GEngine && DelayedUpdateTimerHandle.IsValid())
	{
		if (UWorld* World = GEngine->GetWorldFromContextObject(OwningContextObject.Get(), EGetWorldErrorMode::LogAndReturnNull))
		{
			World->GetTimerManager().ClearTimer(DelayedUpdateTimerHandle);
		}
	}

	if (UFortKismetLibrary::InEditor(OwningContextObject.Get()))
	{
		FEditorScriptExecutionGuard ScriptGuard;
		OnUpdated.Broadcast(TimeOfDayManager);
	}
	else
	{
		OnUpdated.Broadcast(TimeOfDayManager);
	}
}

void UFortAsyncAction_WaitForTimeOfDayManagerUpdated::RegisterWithGameInstance(const UObject* WorldContextObject)
{
	Super::RegisterWithGameInstance(WorldContextObject);

#if WITH_EDITOR
	if (UFortKismetLibrary::InEditor(const_cast<UObject*>(WorldContextObject)))
	{
		if (UEditorUtilitySubsystem* EditorUtilitySubsystem = GEditor->GetEditorSubsystem<UEditorUtilitySubsystem>())
		{
			EditorUtilitySubsystem->RegisterReferencedObject(this);
		}
	}
#endif
}

void UFortAsyncAction_WaitForTimeOfDayManagerUpdated::SetReadyToDestroy()
{
#if WITH_EDITOR
	if (GEditor)
	{
		if (UEditorUtilitySubsystem* EditorUtilitySubsystem = GEditor->GetEditorSubsystem<UEditorUtilitySubsystem>())
		{
			EditorUtilitySubsystem->UnregisterReferencedObject(this);
		}
	}
#endif

	if (UFortVolumeTimeOfDayComponent* TimeOfDayComponent = VolumeTimeOfDayComponent.Get())
	{
		if (TimeOfDayManagerUpdatedHandle.IsValid())
		{
			TimeOfDayComponent->OnTimeOfDayManagerChanged.Remove(TimeOfDayManagerUpdatedHandle);
		}

		if (AActor* Owner = TimeOfDayComponent->GetOwner())
		{
			Owner->OnEndPlay.RemoveDynamic(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleOwningActorDeath);
		}
	}

	if (AFortGameStateBase* GameState = GameStateBase.Get())
	{
		if (TimeOfDayManagerUpdatedHandle.IsValid())
		{
			GameState->OnTimeOfDayManagerChanged.Remove(TimeOfDayManagerUpdatedHandle);
		}

		GameState->OnEndPlay.RemoveDynamic(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleOwningActorDeath);
	}

	if (AFortWorldSettings* FortWorldSettings = WorldSettings.Get())
	{
		if (TimeOfDayManagerUpdatedHandle.IsValid())
		{
			FortWorldSettings->OnTimeOfDayManagerChanged.Remove(TimeOfDayManagerUpdatedHandle);
		}

		FortWorldSettings->OnEndPlay.RemoveDynamic(this, &UFortAsyncAction_WaitForTimeOfDayManagerUpdated::HandleOwningActorDeath);
	}

	if (GEngine)
	{
		if (UWorld* World = GEngine->GetWorldFromContextObject(OwningContextObject.Get(), EGetWorldErrorMode::LogAndReturnNull))
		{
			World->GetTimerManager().ClearAllTimersForObject(this);
		}
	}

	Super::SetReadyToDestroy();
}

UFortAsyncAction_WaitForTimeOfDayManagerUpdated* UFortAsyncAction_WaitForTimeOfDayManagerUpdated::WaitForTimeOfDayManagerUpdated(UObject* OwningContextObject, EFortWaitForTimeOfDayManagerUpdatedBehavior Behavior)
{
	if (OwningContextObject == nullptr)
	{
		return nullptr;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(OwningContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (World == nullptr)
	{
		return nullptr;
	}

	UFortAsyncAction_WaitForTimeOfDayManagerUpdated* Action = NewObject<UFortAsyncAction_WaitForTimeOfDayManagerUpdated>();
	if (Action)
	{
		Action->OwningContextObject = OwningContextObject;
		Action->Behavior = Behavior;
		Action->RegisterWithGameInstance(World);
	}
	return Action;
}
