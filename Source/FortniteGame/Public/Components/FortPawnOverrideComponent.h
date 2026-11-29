// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/FortPawnComponent.h"
#include "FortPawnOverrideComponent.generated.h"

class AActor;

UCLASS(MinimalAPI, HideCategories=("Trigger", "PhysicsVolume"))
class UFortPawnOverrideComponent : public UFortPawnComponent
{
	GENERATED_BODY()

public:
	FORTNITEGAME_API virtual bool GetViewTargetOverride(AActor*& OutViewTarget) const;

};
