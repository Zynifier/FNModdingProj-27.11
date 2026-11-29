// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/GameplayMessageTypes.h"
#include "GameplayEventRouterComponent.h"
#include "GameplayEventRouterTypes.h"
#include "GameplayEventRouterSubsystem.generated.h"

class AActor;
class UGameplayEventRouterComponent;
class UObject;

GAMEPLAYEVENTROUTER_API DECLARE_LOG_CATEGORY_EXTERN(LogGameplayEventRouter, Log, All);

UCLASS()
class GAMEPLAYEVENTROUTER_API UGameplayEventRouterSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Gameplay Event Router", meta=(WorldContext="WorldContextObject"))
	static void ClearEventStateBackwardCompatible(UObject* WorldContextObject, FEventMessageTag Channel, UGameplayEventRouterComponent* Target, const UObject* EventType);

	UFUNCTION(BlueprintCallable, Category="Gameplay Event Router", meta=(WorldContext="WorldContextObject"))
	static void ClearEventStateByContextBackwardCompatible(UObject* WorldContextObject, FEventMessageTag Channel, UGameplayEventRouterComponent* Target, const UObject* EventType, const UObject* Context);

	UFUNCTION(BlueprintCallable, Category="Gameplay Event Router")
	static UGameplayEventRouterComponent* GetEventRouter(UClass* Scope, AActor* ContextActor);

	UFUNCTION(BlueprintPure, Category="Gameplay Event Router", meta=(WorldContext="WorldContextObject"))
	static UGameplayEventRouterComponent* GetGlobalEventRouter(const UObject* WorldContextObject);

	UFUNCTION(CustomThunk, BlueprintCallable, Category="Gameplay Event Router", meta=(AllowAbstract="false", CustomStructureParam="EventData", DisplayName="Broadcast Event Backward Compatible", WorldContext="WorldContextObject"))
	static bool K2_BroadcastEventBackwardCompatible(UObject* WorldContextObject, UGameplayEventRouterComponent* Target, FEventMessageTag Channel, const int32& EventData, UPARAM(DisplayName="Context") UObject* EventContext = nullptr);
	DECLARE_FUNCTION(execK2_BroadcastEventBackwardCompatible);

	UFUNCTION(CustomThunk, BlueprintCallable, Category="Gameplay Event Router", meta=(AllowAbstract="false", CustomStructureParam="EventData", DisplayName="Broadcast Stateful Event Backward Compatible", WorldContext="WorldContextObject"))
	static bool K2_BroadcastStatefulEventBackwardCompatible(UObject* WorldContextObject, UGameplayEventRouterComponent* Target, FEventMessageTag Channel, const int32& EventData, UPARAM(DisplayName="Context") UObject* EventContext = nullptr);
	DECLARE_FUNCTION(execK2_BroadcastStatefulEventBackwardCompatible);

	template <typename T, typename TObjectType>
	static FGameplayEventListenerBackwardCompatibleHandle StartListeningToGlobalEventBackwardCompatible(UObject* WorldContextObject, FEventMessageTag Channel, TObjectType* Object, void (TObjectType::*Function)(FEventMessageTag, const T&), UObject* EventContext = nullptr, bool bCallImmediatelyIfStateful = false)
	{
		FGameplayEventListenerBackwardCompatibleHandle Handle;
		UScriptStruct* EventType = T::StaticStruct();

		UGameplayEventRouterComponent* Router = GetGlobalEventRouter(WorldContextObject);
		if (Router)
		{
			TWeakObjectPtr<TObjectType> WeakObject(Object);
			TFunction<void(FEventMessageTag, const void*)> Listener = [WeakObject, Function](FEventMessageTag EventChannel, const void* Payload)
			{
				if (TObjectType* StrongObject = WeakObject.Get())
				{
					(StrongObject->*Function)(EventChannel, *static_cast<const T*>(Payload));
				}
			};

			UE_LOG(LogGameplayEventRouter, Verbose, TEXT("Listening to event %s on router %s %p for context %s"), *EventType->GetName(), *Router->GetName(), Router, EventContext ? *EventContext->GetName() : TEXT("None"));

			Handle.EventRouterHandle = Router->StartListeningToEventInternal(EventType, MoveTemp(Listener), EventContext, bCallImmediatelyIfStateful);
		}
		else
		{
			UE_LOG(LogGameplayEventRouter, Warning, TEXT("Failed to find global router for event %s"), *EventType->GetName());
		}

		return Handle;
	}

protected:
	UPROPERTY()
	TArray<FGameplayEventGlobalRouterPendingListenerData> PendingGlobalRouterListenerDatas;

};

