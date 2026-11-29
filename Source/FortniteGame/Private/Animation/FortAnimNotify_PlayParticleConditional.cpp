// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayParticleConditional.h"

void UFortAnimNotify_PlayParticleConditional::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (ShouldTriggerAnimNotify(MeshComp, Animation))
	{
		Super::Notify(MeshComp, Animation, EventReference);
	}
}
