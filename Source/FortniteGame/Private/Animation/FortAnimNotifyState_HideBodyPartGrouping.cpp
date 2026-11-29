// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_HideBodyPartGrouping.h"
#include "Components/SkeletalMeshComponent.h"

void UFortAnimNotifyState_HideBodyPartGrouping::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	SetBodyPartGroupingVisibility(MeshComp, false);
}

void UFortAnimNotifyState_HideBodyPartGrouping::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	SetBodyPartGroupingVisibility(MeshComp, true);
}

void UFortAnimNotifyState_HideBodyPartGrouping::SetBodyPartGroupingVisibility(USkeletalMeshComponent* MeshComp, bool bVisible) const
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		PlayerPawn->SetBodyPartGroupingVisibility(BodyPartVisibilityGrouping, bVisible);
	}
}
