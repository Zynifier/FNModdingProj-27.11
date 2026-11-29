// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cosmetics/Items/AthenaCharacterPartItemDefinition.h"
#include "AthenaHatItemDefinition.generated.h"

UCLASS(BlueprintType, HideCategories=("Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition"))
class UAthenaHatItemDefinition : public UAthenaCharacterPartItemDefinition
{
	GENERATED_BODY()

public:
	UAthenaHatItemDefinition(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

};

