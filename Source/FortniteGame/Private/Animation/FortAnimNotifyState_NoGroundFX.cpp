// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_NoGroundFX.h"
#include "Athena/FortPlayerPawnAthena.h"
#include "Components/SkeletalMeshComponent.h"

UFortAnimNotifyState_NoGroundFX::UFortAnimNotifyState_NoGroundFX()
{
}

void UFortAnimNotifyState_NoGroundFX::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(MeshComp->GetOwner()))
	{
		PlayerPawn->bNoGroundFX = true;
	}
}

void UFortAnimNotifyState_NoGroundFX::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(MeshComp->GetOwner()))
	{
		PlayerPawn->bNoGroundFX = false;
	}
}
