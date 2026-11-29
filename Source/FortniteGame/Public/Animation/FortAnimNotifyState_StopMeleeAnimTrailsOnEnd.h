// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_StopMeleeAnimTrailsOnEnd.generated.h"

UCLASS(HideCategories=("Object"), meta=(DisplayName="Stop MeleeAnimTrails On End"))
class UFortAnimNotifyState_StopMeleeAnimTrailsOnEnd : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UFortAnimNotifyState_StopMeleeAnimTrailsOnEnd();

	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

};

