// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cosmetics/Items/FortMontageItemDefinitionBase.h"
#include "AthenaVictoryPoseItemDefinition.generated.h"

UCLASS(BlueprintType, HideCategories=("Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition", "Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition"))
class UAthenaVictoryPoseItemDefinition : public UFortMontageItemDefinitionBase
{
	GENERATED_BODY()

public:
	UAthenaVictoryPoseItemDefinition(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

};

