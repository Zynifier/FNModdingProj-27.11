// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_RootMotionInterrupt.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotifyState_RootMotionInterrupt::UFortAnimNotifyState_RootMotionInterrupt(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MontageInterrupt = EMontageInterrupt::Any;
	bAllowMoveInput = true;
}

void UFortAnimNotifyState_RootMotionInterrupt::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	if (PlayerPawn && Montage)
	{
		PlayerPawn->BeginRootMotionInterrupt(this, Montage);
	}

	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UFortAnimNotifyState_RootMotionInterrupt::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	if (PlayerPawn && Montage)
	{
		PlayerPawn->EndRootMotionInterrupt(this);
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
