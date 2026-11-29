// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SignificanceManager.h"
#include "FortSignificanceManager.generated.h"

class AFortHLODSMActor;

UCLASS(MinimalAPI)
class UFortSignificanceManager : public USignificanceManager
{
	GENERATED_BODY()

public:
	FORTNITEGAME_API void AddHLODActor(AFortHLODSMActor* HLODActor);
	FORTNITEGAME_API void RemoveHLODActor(AFortHLODSMActor* HLODActor);
	FORTNITEGAME_API static bool AreHLODsVisible();

private:
	TArray<AFortHLODSMActor*> HLODActors;
};

