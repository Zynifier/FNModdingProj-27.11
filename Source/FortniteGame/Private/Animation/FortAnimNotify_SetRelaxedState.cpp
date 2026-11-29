// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_SetRelaxedState.h"
#include "Components/SkeletalMeshComponent.h"

void UFortAnimNotify_SetRelaxedState::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (UFortAnimInstance* FortAnimInstance = Cast<UFortAnimInstance>(MeshComp->GetAnimInstance()))
	{
		FortAnimInstance->SetRequestedRelaxedState(NewRelaxedState);
	}
}
