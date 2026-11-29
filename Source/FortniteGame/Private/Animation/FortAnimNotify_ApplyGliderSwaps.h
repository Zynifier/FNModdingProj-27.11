// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "FortAnimNotify_ApplyGliderSwaps.generated.h"

UCLASS(HideCategories=("Object"), meta=(DisplayName="Start Glider Swaps"))
class UFortAnimNotify_StartGliderSwaps : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;

};

UCLASS(HideCategories=("Object"), meta=(DisplayName="Stop Glider Swaps"))
class UFortAnimNotify_StopGliderSwaps : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;

};

