// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_StopMeleeAnimTrailsOnEnd.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotifyState_StopMeleeAnimTrailsOnEnd::UFortAnimNotifyState_StopMeleeAnimTrailsOnEnd()
{
}

void UFortAnimNotifyState_StopMeleeAnimTrailsOnEnd::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
}

void UFortAnimNotifyState_StopMeleeAnimTrailsOnEnd::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		PlayerPawn->AnimTrailsNotify(false);
	}
}
