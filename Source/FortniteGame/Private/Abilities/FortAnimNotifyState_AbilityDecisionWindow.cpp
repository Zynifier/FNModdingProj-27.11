// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotifyState_AbilityDecisionWindow.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

UFortAnimNotifyState_AbilityDecisionWindow::UFortAnimNotifyState_AbilityDecisionWindow(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DefaultNextSection = NAME_Default;
}

FString UFortAnimNotifyState_AbilityDecisionWindow::GetNotifyName_Implementation() const
{
	return TEXT("DecisionWindow");
}

#if WITH_EDITOR
void UFortAnimNotifyState_AbilityDecisionWindow::OnAnimNotifyCreatedInEditor(FAnimNotifyEvent& ContainingAnimNotifyEvent)
{
	ContainingAnimNotifyEvent.MontageTickType = EMontageNotifyTickType::BranchingPoint;
}
#endif

void UFortAnimNotifyState_AbilityDecisionWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		FortPawn->BeginAbilityDecisionWindow(Animation, this);
	}

	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UFortAnimNotifyState_AbilityDecisionWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		FortPawn->EndAbilityDecisionWindow(Animation, this);
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
