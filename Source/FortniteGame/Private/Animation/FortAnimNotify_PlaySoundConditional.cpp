// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlaySoundConditional.h"

void UFortAnimNotify_PlaySoundConditional::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (ShouldTriggerAnimNotify(MeshComp, Animation))
	{
		Super::Notify(MeshComp, Animation, EventReference);
	}
}
