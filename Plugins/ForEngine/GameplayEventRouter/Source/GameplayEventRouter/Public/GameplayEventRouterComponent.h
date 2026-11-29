// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/GameFrameworkInitStateInterface.h"
#include "GameFramework/GameplayMessageTypes.h"
#include "UObject/StructOnScope.h"
#include "GameplayEventRouterTypes.h"
#include "GameplayEventRouterComponent.generated.h"

class UObject;
class UScriptStruct;

UCLASS(NotBlueprintable)
class GAMEPLAYEVENTROUTER_API UGameplayEventRouterComponent : public UActorComponent, public IGameFrameworkInitStateInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Gameplay Event Router")
	void ClearEventState(const UObject* EventType);

	UFUNCTION(BlueprintCallable, Category="Gameplay Event Router")
	void ClearEventStateByContext(const UObject* EventType, const UObject* Context);

	UFUNCTION(BlueprintPure, Category="Gameplay Event Router")
	bool HasValidEventState(const UObject* EventType, const UObject* Context = nullptr) const;

	UFUNCTION(BlueprintCallable)
	void StopListeningToEvent(UPARAM(ref) FGameplayEventListenerHandle& HandleToRemove);

	FGameplayEventListenerHandle StartListeningToEventInternal(const UScriptStruct* EventType, TFunction<void(FEventMessageTag, const void*)> Listener, const UObject* EventContext, bool bCallImmediatelyIfStateful, int32 HandleId = -1);

	bool BroadcastEventInternal(const UScriptStruct* EventType, const void* EventData, UObject* EventContext, bool bStateful, FEventMessageTag Channel = FEventMessageTag());

protected:
	UFUNCTION(CustomThunk, BlueprintCallable, Category="Gameplay Event Router", meta=(AllowAbstract="false", CustomStructureParam="EventData", DisplayName="Broadcast Event"))
	bool K2_BroadcastEvent(const int32& EventData, UPARAM(DisplayName="Context") UObject* EventContext = nullptr);
	DECLARE_FUNCTION(execK2_BroadcastEvent);

	UFUNCTION(CustomThunk, BlueprintCallable, Category="Gameplay Event Router", meta=(AllowAbstract="false", CustomStructureParam="EventData", DisplayName="Broadcast Stateful Event"))
	bool K2_BroadcastStatefulEvent(const int32& EventData, UPARAM(DisplayName="Context") UObject* EventContext = nullptr);
	DECLARE_FUNCTION(execK2_BroadcastStatefulEvent);

private:
	struct FRegisteredListener
	{
		TFunction<void(FEventMessageTag, const void*)> Callback;
		TWeakObjectPtr<UObject> EventType;
		TWeakObjectPtr<UObject> EventContext;
		bool bCallImmediatelyIfStateful = false;
	};

	struct FSavedEvent
	{
		TWeakObjectPtr<UObject> Context;
		FEventMessageTag Channel;
		TSharedPtr<FStructOnScope> Data;
	};

	void SaveEventState(const UScriptStruct* EventType, const void* EventData, UObject* EventContext, FEventMessageTag Channel);

	TMap<int32, FRegisteredListener> Listeners;

	TMap<const UScriptStruct*, TArray<FSavedEvent>> SavedEvents;

};
