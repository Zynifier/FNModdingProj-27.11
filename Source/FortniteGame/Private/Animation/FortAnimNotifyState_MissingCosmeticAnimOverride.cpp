// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_MissingCosmeticAnimOverride.h"
#include "Animation/PlayerAnimInstances/FortPlayerAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

void UFortAnimNotifyState_MissingCosmeticAnimOverride::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	UFortPlayerAnimInstance* PlayerAnimInstance = MeshComp ? Cast<UFortPlayerAnimInstance>(MeshComp->GetAnimInstance()) : nullptr;
	AFortPlayerPawn* PlayerPawn = MeshComp ? Cast<AFortPlayerPawn>(MeshComp->GetOwner()) : nullptr;
	if (!PlayerAnimInstance || !PlayerPawn)
	{
		return;
	}

	if (USkeletalMeshComponent* PartMeshComponent = PlayerPawn->GetSkeletalMeshForPartType(PartTypeToCheck))
	{
		UAnimInstance* PartAnimInstance = PartMeshComponent->GetAnimInstance();
		if (!PartAnimInstance->IsA(RequiredAnimInstanceClass.Get()))
		{
			PlayerAnimInstance->SetMissingCosmeticOverrides(UpperBodyOverride, LowerBodyOverride, LowerBodyInMotionOverride);
		}
	}
}

void UFortAnimNotifyState_MissingCosmeticAnimOverride::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (UFortPlayerAnimInstance* PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(MeshComp->GetAnimInstance()))
	{
		PlayerAnimInstance->ClearMissingCosmeticOverrides();
	}
}
