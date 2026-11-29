// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cosmetics/Items/AthenaCosmeticItemDefinition.h"
#include "AthenaCallingCardItemDefinition.generated.h"

UCLASS(BlueprintType, HideCategories=("Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition"))
class UAthenaCallingCardItemDefinition : public UAthenaCosmeticItemDefinition
{
	GENERATED_BODY()

public:
	UAthenaCallingCardItemDefinition(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

};

