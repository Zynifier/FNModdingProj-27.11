// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FGF_GameMode.h"
#include "FortGameModeBase.generated.h"

UCLASS(HideCategories=("Info", "Rendering", "MovementReplication", "Replication", "Actor", "Input", "Movement", "Collision", "Rendering", "HLOD", "WorldPartition", "DataLayers", "Transformation"), ShowCategories=("Input|MouseInput", "Input|TouchInput"))
class AFortGameModeBase : public AFGF_GameMode
{
	GENERATED_BODY()

public:
	AFortGameModeBase(const FObjectInitializer& ObjectInitializer);

};

