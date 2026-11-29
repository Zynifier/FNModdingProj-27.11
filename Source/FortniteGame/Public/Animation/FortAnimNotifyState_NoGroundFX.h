// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_NoGroundFX.generated.h"

UCLASS(MinimalAPI, HideCategories=("Object"))
class UFortAnimNotifyState_NoGroundFX : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UFortAnimNotifyState_NoGroundFX();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

};

