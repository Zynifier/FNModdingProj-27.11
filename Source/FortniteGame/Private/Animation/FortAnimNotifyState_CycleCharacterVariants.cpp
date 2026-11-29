// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_CycleCharacterVariants.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

FString UFortAnimNotifyState_CycleCharacterVariants::GetNotifyName_Implementation() const
{
	return TEXT("Swap Variant +");
}

void UFortAnimNotifyState_CycleCharacterVariants::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		UFortAnimNotify_CycleCharacterVariants::CycleCharacterVariants(PlayerPawn, TransitionData);
	}
}
