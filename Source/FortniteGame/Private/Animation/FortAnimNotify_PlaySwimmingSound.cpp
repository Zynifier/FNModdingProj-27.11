// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlaySwimmingSound.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

UFortAnimNotify_PlaySwimmingSound::UFortAnimNotify_PlaySwimmingSound()
{
	SoundType = EFortSwimmingAudioType::Normal;
}

void UFortAnimNotify_PlaySwimmingSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		FortPawn->PlaySwimmingSound(SoundType);
	}
}
