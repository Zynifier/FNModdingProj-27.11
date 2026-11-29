// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayConsumeSound.h"
#include "Athena/FortPlayerPawnAthena.h"
#include "Components/SkeletalMeshComponent.h"

void UFortAnimNotify_PlayConsumeSound::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(MeshComp->GetOwner()))
	{
		PlayerPawn->StartConsumableUseAudio(Sound);
	}
}
