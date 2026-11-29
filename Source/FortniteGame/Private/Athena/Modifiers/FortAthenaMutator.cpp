// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/Modifiers/FortAthenaMutator.h"
#include "GameFramework/PlayerController.h"

void AFortAthenaMutator::NotifyPlayerInit(APlayerController* Player)
{
	if (ShouldHandleInitNewPlayer(Player))
	{
		if (bOnlyNotifyPlayerInitOnce)
		{
			InitializedPlayerControllers.Add(TWeakObjectPtr<APlayerController>(Player));
		}
		HandleInitNewPlayer(Player);
	}
}

bool AFortAthenaMutator::ShouldHandleInitNewPlayer(APlayerController* Player)
{
	if (ensure(Player) && IsMutatorActive())
	{
		if (!bOnlyNotifyPlayerInitOnce)
		{
			return true;
		}
		return !InitializedPlayerControllers.Contains(TWeakObjectPtr<APlayerController>(Player));
	}
	return false;
}

AFortGameplayMutator* AFortAthenaMutator::GetGameplayMutatorByClass(const UObject* ContextObject, const TSubclassOf<AFortGameplayMutator> MutatorClass)
{
	return nullptr;
}
