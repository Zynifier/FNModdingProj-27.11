// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortGameModeBase.h"
#include "FortGameStateBase.h"

AFortGameModeBase::AFortGameModeBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GameStateClass = AFortGameStateBase::StaticClass();
}
