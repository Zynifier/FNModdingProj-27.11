// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Pawns/FortPlayerPawn.h"
#include "FortAnimNotifyState_HideBodyPartGrouping.generated.h"

UCLASS(HideCategories=("Object"))
class UFortAnimNotifyState_HideBodyPartGrouping : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

private:
	void SetBodyPartGroupingVisibility(USkeletalMeshComponent* MeshComp, bool bVisible) const;

public:
	UPROPERTY(EditAnywhere, Category="HideBodyPartGrouping")
	EBodyPartVisibilityGrouping BodyPartVisibilityGrouping;

};

