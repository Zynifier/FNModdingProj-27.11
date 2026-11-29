// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_ConsumeSound.h"
#include "Athena/FortPlayerPawnAthena.h"
#include "Components/SkeletalMeshComponent.h"

void UFortAnimNotifyState_ConsumeSound::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(MeshComp->GetOwner()))
	{
		PlayerPawn->StartConsumableUseAudio(ConsumeUseSound);
	}
}

void UFortAnimNotifyState_ConsumeSound::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(MeshComp->GetOwner()))
	{
		PlayerPawn->StopConsumableUseAudio();
	}
}
