// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Cosmetics/Items/AthenaCosmeticItemDefinition.h"
#include "AthenaRewardEventGraphCosmeticItemDefinition.generated.h"

UCLASS(BlueprintType, HideCategories=("FrontendPreview", "ReleaseVersion", "Display", "Preview", "Visual", "Series", "Sacrifice", "Conversion", "AccountItem", "InventoryLimit", "Rating", "Level", "Tooltips", "Functionality", "FortItemDefinition"))
class UAthenaRewardEventGraphCosmeticItemDefinition : public UAthenaCosmeticItemDefinition
{
	GENERATED_BODY()

public:
	UAthenaRewardEventGraphCosmeticItemDefinition(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

};

