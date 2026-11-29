// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEventRouterTypes.generated.h"

class UGameplayEventRouterComponent;
class UObject;

UENUM(BlueprintType)
enum class EEventBubblingRule : uint8
{
	None = 0,
	Down = 1,
	Up = 2,
};

USTRUCT()
struct FGameplayEventGlobalRouterPendingListenerData
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TObjectPtr<UObject> EventType;

	UPROPERTY()
	TObjectPtr<UObject> EventContext;

};

USTRUCT()
struct FGameplayEventId
{
	GENERATED_BODY()

	FGameplayEventId()
		: EventName(NAME_None)
		, Id(-1)
	{
	}

	FName EventName;

	int32 Id;
};

USTRUCT()
struct FGameplayEventListenerData
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TObjectPtr<UObject> EventType;

	UPROPERTY()
	TObjectPtr<UObject> EventContext;

};

USTRUCT(BlueprintType)
struct FGameplayEventListenerHandle
{
	GENERATED_BODY()

	FGameplayEventListenerHandle()
		: Handle(-1)
	{
	}

	TWeakObjectPtr<UObject> EventType;

	TWeakObjectPtr<UObject> EventContext;

private:
	UPROPERTY()
	int32 Handle;

public:
	TWeakObjectPtr<UGameplayEventRouterComponent> Router;

	friend class UGameplayEventRouterComponent;
};

USTRUCT(BlueprintType)
struct FGameplayEventListenerBackwardCompatibleHandle
{
	GENERATED_BODY()

	FGameplayEventListenerBackwardCompatibleHandle()
		: EventOwner(nullptr)
		, MessageListenerStorage()
	{
	}

	FGameplayEventId EventId;

	TWeakObjectPtr<UObject> EventOwner;

	FGameplayEventListenerHandle EventRouterHandle;

	alignas(8) uint8 MessageListenerStorage[0x20];
};

USTRUCT()
struct GAMEPLAYEVENTROUTER_API FGameplayEventListenerList
{
	GENERATED_BODY()

};
