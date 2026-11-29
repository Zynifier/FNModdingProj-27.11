// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotifyState_AllowBlockedActions.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

FString UFortAnimNotifyState_AllowBlockedActions::GetNotifyName_Implementation() const
{
	return TEXT("AllowBlockedActions");
}

#if WITH_EDITOR
void UFortAnimNotifyState_AllowBlockedActions::OnAnimNotifyCreatedInEditor(FAnimNotifyEvent& ContainingAnimNotifyEvent)
{
	ContainingAnimNotifyEvent.MontageTickType = EMontageNotifyTickType::BranchingPoint;
}
#endif

void UFortAnimNotifyState_AllowBlockedActions::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		FortPawn->SetAbilityActionsBlockedFromAnimation(Animation, false);
	}

	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UFortAnimNotifyState_AllowBlockedActions::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		FortPawn->SetAbilityActionsBlockedFromAnimation(Animation, true);
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
