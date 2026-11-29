// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cosmetics/Items/FortMontageItemDefinitionBase.h"
#include "AthenaConsumableEmoteItemDefinition.generated.h"

UCLASS(BlueprintType, HideCategories=("Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition", "Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition"))
class UAthenaConsumableEmoteItemDefinition : public UFortMontageItemDefinitionBase
{
	GENERATED_BODY()

public:
	UAthenaConsumableEmoteItemDefinition(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

};

