// Copyright Epic Games, Inc. All Rights Reserved.

#include "PlayspaceLibrary.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/OnlineReplStructs.h"
#include "Playspace.h"
#include "PlayspaceManagerComponent.h"
#include "PlayspaceUsers.h"

void UPlayspaceLibrary::DestroyPlayspace(APlayspace* PlayspaceToDestroy)
{
}

APlayspace* UPlayspaceLibrary::GetPlayspaceForActor(const UObject* WorldContextObject, AActor* InActor)
{
	return nullptr;
}

APlayspace* UPlayspaceLibrary::GetPlayspaceForUser(const UObject* WorldContextObject, const FUniqueNetIdRepl& UserId)
{
	FPlayspaceUser PlayspaceUser;
	UPlayspaceManagerComponent* PlayspaceManagerComponent = nullptr;
	if (GEngine != nullptr)
	{
		if (UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull))
		{
			if (AGameStateBase* GameState = World->GetGameState())
			{
				PlayspaceManagerComponent = GameState->FindComponentByClass<UPlayspaceManagerComponent>();
				if (PlayspaceManagerComponent == nullptr && GameState->GetLocalRole() == ROLE_Authority)
				{
					PlayspaceManagerComponent = NewObject<UPlayspaceManagerComponent>(GameState, TEXT("PlayspaceManagerComponent"));
					PlayspaceManagerComponent->RegisterComponent();
				}
			}
		}
	}

	if (PlayspaceManagerComponent != nullptr && PlayspaceManagerComponent->RootPlayspace != nullptr)
	{
		if (PlayspaceManagerComponent->RootPlayspace->PlayspaceUsers.FindUser(UserId, PlayspaceUser))
		{
			return PlayspaceUser.LeafPlayspace;
		}
	}

	return nullptr;
}
