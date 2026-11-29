// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameplayEventRouterComponent.h"
#include "GameplayEventRouterSubsystem.h"

#ifndef FORTSTUB_SKIP_THUNK_PARAMS
#define FORTSTUB_SKIP_THUNK_PARAMS
static void FortStub_SkipThunkParams(FFrame& Stack, UFunction* Function)
{
	if (Function)
	{
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				continue;
			}
			void* Temp = FMemory::Malloc(It->GetSize(), It->GetMinAlignment());
			It->InitializeValue(Temp);
			Stack.StepCompiledIn(Temp, It->GetClass());
			It->DestroyValue(Temp);
			FMemory::Free(Temp);
		}
	}
	P_FINISH;
}
#endif

static int32 GNextGameplayEventListenerHandle = 0;

void UGameplayEventRouterComponent::ClearEventState(const UObject* EventType)
{
	const UScriptStruct* StructType = Cast<UScriptStruct>(EventType);
	if (!StructType)
	{
		return;
	}

	SavedEvents.Remove(StructType);
}

void UGameplayEventRouterComponent::ClearEventStateByContext(const UObject* EventType, const UObject* Context)
{
	const UScriptStruct* StructType = Cast<UScriptStruct>(EventType);
	if (!StructType)
	{
		return;
	}

	if (TArray<FSavedEvent>* Events = SavedEvents.Find(StructType))
	{
		Events->RemoveAll([Context](const FSavedEvent& SavedEvent)
		{
			return SavedEvent.Context.Get() == Context;
		});

		if (Events->IsEmpty())
		{
			SavedEvents.Remove(StructType);
		}
	}
}

bool UGameplayEventRouterComponent::HasValidEventState(const UObject* EventType, const UObject* Context) const
{
	const UScriptStruct* StructType = Cast<UScriptStruct>(EventType);
	if (!StructType)
	{
		return false;
	}

	const TArray<FSavedEvent>* Events = SavedEvents.Find(StructType);
	if (!Events)
	{
		return false;
	}

	if (!Context)
	{
		return Events->Num() > 0;
	}

	for (const FSavedEvent& SavedEvent : *Events)
	{
		if (SavedEvent.Context.Get() == Context)
		{
			return true;
		}
	}

	return false;
}

DEFINE_FUNCTION(UGameplayEventRouterComponent::execK2_BroadcastEvent)
{
	Stack.MostRecentPropertyAddress = nullptr;
	Stack.MostRecentProperty = nullptr;
	Stack.StepCompiledIn<FStructProperty>(nullptr);
	void* StructAddress = Stack.MostRecentPropertyAddress;
	FStructProperty* StructProperty = CastField<FStructProperty>(Stack.MostRecentProperty);
	P_GET_OBJECT(UObject, EventContext);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)RESULT_PARAM = (StructProperty && StructAddress) ? P_THIS->BroadcastEventInternal(StructProperty->Struct, StructAddress, EventContext, false) : false;
	P_NATIVE_END;
}
bool UGameplayEventRouterComponent::K2_BroadcastEvent(const int32& EventData, UObject* EventContext)
{
	return false;
}

DEFINE_FUNCTION(UGameplayEventRouterComponent::execK2_BroadcastStatefulEvent)
{
	Stack.MostRecentPropertyAddress = nullptr;
	Stack.MostRecentProperty = nullptr;
	Stack.StepCompiledIn<FStructProperty>(nullptr);
	void* StructAddress = Stack.MostRecentPropertyAddress;
	FStructProperty* StructProperty = CastField<FStructProperty>(Stack.MostRecentProperty);
	P_GET_OBJECT(UObject, EventContext);
	P_FINISH;
	P_NATIVE_BEGIN;
	*(bool*)RESULT_PARAM = (StructProperty && StructAddress) ? P_THIS->BroadcastEventInternal(StructProperty->Struct, StructAddress, EventContext, true) : false;
	P_NATIVE_END;
}
bool UGameplayEventRouterComponent::K2_BroadcastStatefulEvent(const int32& EventData, UObject* EventContext)
{
	return false;
}

void UGameplayEventRouterComponent::StopListeningToEvent(FGameplayEventListenerHandle& HandleToRemove)
{
	if (HandleToRemove.Handle == -1)
	{
		UE_LOG(LogGameplayEventRouter, Warning, TEXT("[UGameplayEventRouterComponent::StopListeningToEvent()] %s Trying to unregister an invalid Handle!"), *GetPathName());
	}
	else
	{
		Listeners.Remove(HandleToRemove.Handle);
	}

	HandleToRemove.Handle = -1;
	HandleToRemove.Router = nullptr;
}

FGameplayEventListenerHandle UGameplayEventRouterComponent::StartListeningToEventInternal(const UScriptStruct* EventType, TFunction<void(FEventMessageTag, const void*)> Listener, const UObject* EventContext, bool bCallImmediatelyIfStateful, int32 HandleId)
{
	FGameplayEventListenerHandle ListenerHandle;
	if (!EventType)
	{
		return ListenerHandle;
	}

	ListenerHandle.EventType = const_cast<UScriptStruct*>(EventType);
	ListenerHandle.EventContext = const_cast<UObject*>(EventContext);
	ListenerHandle.Handle = HandleId == -1 ? GNextGameplayEventListenerHandle++ : HandleId;
	ListenerHandle.Router = this;

	FRegisteredListener& NewListener = Listeners.Add(ListenerHandle.Handle);
	NewListener.Callback = Listener;
	NewListener.EventType = const_cast<UScriptStruct*>(EventType);
	NewListener.EventContext = const_cast<UObject*>(EventContext);
	NewListener.bCallImmediatelyIfStateful = bCallImmediatelyIfStateful;

	if (bCallImmediatelyIfStateful)
	{
		if (const TArray<FSavedEvent>* Events = SavedEvents.Find(EventType))
		{
			const TArray<FSavedEvent> EventsCopy = *Events;
			for (const FSavedEvent& SavedEvent : EventsCopy)
			{
				if (!EventContext || SavedEvent.Context.Get() == EventContext)
				{
					Listener(SavedEvent.Channel, SavedEvent.Data->GetStructMemory());
				}
			}
		}
	}

	return ListenerHandle;
}

bool UGameplayEventRouterComponent::BroadcastEventInternal(const UScriptStruct* EventType, const void* EventData, UObject* EventContext, bool bStateful, FEventMessageTag Channel)
{
	if (!EventType || !EventData)
	{
		return false;
	}

	if (bStateful)
	{
		SaveEventState(EventType, EventData, EventContext, Channel);
	}

	TArray<int32> HandleIds;
	Listeners.GenerateKeyArray(HandleIds);

	for (const int32 HandleId : HandleIds)
	{
		const FRegisteredListener* Registered = Listeners.Find(HandleId);
		if (!Registered || Registered->EventType.Get() != EventType)
		{
			continue;
		}

		UObject* ListenerContext = Registered->EventContext.Get();
		if (ListenerContext && ListenerContext != EventContext)
		{
			continue;
		}

		const TFunction<void(FEventMessageTag, const void*)> Callback = Registered->Callback;
		Callback(Channel, EventData);
	}

	return true;
}

void UGameplayEventRouterComponent::SaveEventState(const UScriptStruct* EventType, const void* EventData, UObject* EventContext, FEventMessageTag Channel)
{
	TArray<FSavedEvent>& Events = SavedEvents.FindOrAdd(EventType);

	for (const FSavedEvent& SavedEvent : Events)
	{
		if ((SavedEvent.Context.Get() == nullptr) != (EventContext == nullptr))
		{
			UE_LOG(LogGameplayEventRouter, Warning, TEXT("[UGameplayEventRouterComponent::SaveEventState()] Warning: you're trying to save the same event with both a valid and a null context, this means that when someone tries to listen to the context-less event (nullptr), the nullptr is going to function as a wildcard and return all the saved events and not just the context-less event. The preferred solution is to create a separate event for the context"));
			break;
		}
	}

	FSavedEvent* Existing = Events.FindByPredicate([EventContext](const FSavedEvent& SavedEvent)
	{
		return SavedEvent.Context.Get() == EventContext;
	});

	if (!Existing)
	{
		Existing = &Events.AddDefaulted_GetRef();
	}

	Existing->Context = EventContext;
	Existing->Channel = Channel;
	Existing->Data = MakeShared<FStructOnScope>(EventType);
	EventType->CopyScriptStruct(Existing->Data->GetStructMemory(), EventData);
}
