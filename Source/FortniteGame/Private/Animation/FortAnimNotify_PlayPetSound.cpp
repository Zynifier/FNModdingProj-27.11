// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayPetSound.h"
#include "Athena/FortPlayerPet.h"
#include "Components/SkeletalMeshComponent.h"

UFortAnimNotify_PlayPetSound::UFortAnimNotify_PlayPetSound(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(196, 142, 255, 255);
#endif
}

void UFortAnimNotify_PlayPetSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPet* PlayerPet = Cast<AFortPlayerPet>(MeshComp->GetOwner()))
	{
		PlayerPet->PlayPetSound(PetSoundTag);
	}
}
