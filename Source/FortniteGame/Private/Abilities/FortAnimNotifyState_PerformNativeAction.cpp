// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotifyState_PerformNativeAction.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

FString UFortAnimNotifyState_PerformNativeAction::GetNotifyName_Implementation() const
{
	return TEXT("State - Perform Native Action");
}

void UFortAnimNotifyState_PerformNativeAction::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
		{
			FortPawn->BeginNativeAction(NativeAction);
		}
	}

	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UFortAnimNotifyState_PerformNativeAction::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
		{
			FortPawn->EndNativeAction(NativeAction);
		}
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}

FString UFortAnimNotify_PerformNativeAction::GetNotifyName_Implementation() const
{
	return TEXT("Instant - Perform Native Action");
}

void UFortAnimNotify_PerformNativeAction::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
		{
			FortPawn->BeginNativeAction(NativeAction);
			FortPawn->EndNativeAction(NativeAction);
		}
	}

	Super::Notify(MeshComp, Animation, EventReference);
}
