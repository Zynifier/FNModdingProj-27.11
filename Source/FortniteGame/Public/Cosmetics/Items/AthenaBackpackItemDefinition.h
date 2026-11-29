// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cosmetics/Items/AthenaCharacterPartItemDefinition.h"
#include "AthenaBackpackItemDefinition.generated.h"

UCLASS(MinimalAPI, BlueprintType, HideCategories=("Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition"))
class UAthenaBackpackItemDefinition : public UAthenaCharacterPartItemDefinition
{
	GENERATED_BODY()

public:
	UAthenaBackpackItemDefinition(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

};

