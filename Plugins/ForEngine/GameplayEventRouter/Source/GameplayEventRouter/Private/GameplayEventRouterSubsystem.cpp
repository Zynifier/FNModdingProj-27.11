// Copyright Epic Games, Inc. All Rights Reserved.

#include "GameplayEventRouterSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameState.h"

DEFINE_LOG_CATEGORY(LogGameplayEventRouter);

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

void UGameplayEventRouterSubsystem::ClearEventStateBackwardCompatible(UObject* WorldContextObject, FEventMessageTag Channel, UGameplayEventRouterComponent* Target, const UObject* EventType)
{
	UGameplayEventRouterComponent* Router = Target ? Target : GetGlobalEventRouter(WorldContextObject);
	if (Router)
	{
		Router->ClearEventState(EventType);
	}
}

void UGameplayEventRouterSubsystem::ClearEventStateByContextBackwardCompatible(UObject* WorldContextObject, FEventMessageTag Channel, UGameplayEventRouterComponent* Target, const UObject* EventType, const UObject* Context)
{
	UGameplayEventRouterComponent* Router = Target ? Target : GetGlobalEventRouter(WorldContextObject);
	if (Router)
	{
		Router->ClearEventStateByContext(EventType, Context);
	}
}

UGameplayEventRouterComponent* UGameplayEventRouterSubsystem::GetEventRouter(UClass* Scope, AActor* ContextActor)
{
	if (!Scope || !ContextActor)
	{
		return nullptr;
	}

	return ContextActor->FindComponentByClass<UGameplayEventRouterComponent>();
}

UGameplayEventRouterComponent* UGameplayEventRouterSubsystem::GetGlobalEventRouter(const UObject* WorldContextObject)
{
	if (!GEngine)
	{
		return nullptr;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
	{
		return nullptr;
	}

	AGameState* GameState = Cast<AGameState>(World->GetGameState());
	if (!GameState)
	{
		for (TActorIterator<AGameState> It(World); It; ++It)
		{
			GameState = *It;
		}

		if (!GameState)
		{
			return nullptr;
		}
	}

	return GameState->FindComponentByClass<UGameplayEventRouterComponent>();
}

DEFINE_FUNCTION(UGameplayEventRouterSubsystem::execK2_BroadcastEventBackwardCompatible)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_OBJECT(UGameplayEventRouterComponent, Target);
	P_GET_STRUCT(FEventMessageTag, Channel);
	Stack.MostRecentPropertyAddress = nullptr;
	Stack.MostRecentProperty = nullptr;
	Stack.StepCompiledIn<FStructProperty>(nullptr);
	void* StructAddress = Stack.MostRecentPropertyAddress;
	FStructProperty* StructProperty = CastField<FStructProperty>(Stack.MostRecentProperty);
	P_GET_OBJECT(UObject, EventContext);
	P_FINISH;
	P_NATIVE_BEGIN;
	bool bResult = false;
	UGameplayEventRouterComponent* Router = Target ? Target : GetGlobalEventRouter(WorldContextObject);
	if (Router && StructProperty && StructAddress)
	{
		bResult = Router->BroadcastEventInternal(StructProperty->Struct, StructAddress, EventContext, false, Channel);
	}
	*(bool*)RESULT_PARAM = bResult;
	P_NATIVE_END;
}
bool UGameplayEventRouterSubsystem::K2_BroadcastEventBackwardCompatible(UObject* WorldContextObject, UGameplayEventRouterComponent* Target, FEventMessageTag Channel, const int32& EventData, UObject* EventContext)
{
	return false;
}

DEFINE_FUNCTION(UGameplayEventRouterSubsystem::execK2_BroadcastStatefulEventBackwardCompatible)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_OBJECT(UGameplayEventRouterComponent, Target);
	P_GET_STRUCT(FEventMessageTag, Channel);
	Stack.MostRecentPropertyAddress = nullptr;
	Stack.MostRecentProperty = nullptr;
	Stack.StepCompiledIn<FStructProperty>(nullptr);
	void* StructAddress = Stack.MostRecentPropertyAddress;
	FStructProperty* StructProperty = CastField<FStructProperty>(Stack.MostRecentProperty);
	P_GET_OBJECT(UObject, EventContext);
	P_FINISH;
	P_NATIVE_BEGIN;
	bool bResult = false;
	UGameplayEventRouterComponent* Router = Target ? Target : GetGlobalEventRouter(WorldContextObject);
	if (Router && StructProperty && StructAddress)
	{
		bResult = Router->BroadcastEventInternal(StructProperty->Struct, StructAddress, EventContext, true, Channel);
	}
	*(bool*)RESULT_PARAM = bResult;
	P_NATIVE_END;
}
bool UGameplayEventRouterSubsystem::K2_BroadcastStatefulEventBackwardCompatible(UObject* WorldContextObject, UGameplayEventRouterComponent* Target, FEventMessageTag Channel, const int32& EventData, UObject* EventContext)
{
	return false;
}
