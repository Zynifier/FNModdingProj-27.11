// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlaySoundLocalOnly.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"

void UFortAnimNotify_PlaySoundLocalOnly::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	APawn* Pawn = Cast<APawn>(MeshComp->GetOwner());
	if (!Pawn || Pawn->IsLocallyControlled())
	{
		Super::Notify(MeshComp, Animation, EventReference);
	}
}
