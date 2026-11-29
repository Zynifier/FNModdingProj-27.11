// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotify_TriggerGameplayAbility.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

UFortAnimNotify_TriggerGameplayAbility::UFortAnimNotify_TriggerGameplayAbility(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MontageSectionIfBlocked = NAME_Default;
	bSetNextSectionIfBlocked = false;
	MontageSectionIfTargetInvalid = NAME_Default;
}

FString UFortAnimNotify_TriggerGameplayAbility::GetNotifyName_Implementation() const
{
	return TEXT("TriggerAbility");
}

#if WITH_EDITOR
void UFortAnimNotify_TriggerGameplayAbility::OnAnimNotifyCreatedInEditor(FAnimNotifyEvent& ContainingAnimNotifyEvent)
{
	ContainingAnimNotifyEvent.MontageTickType = EMontageNotifyTickType::BranchingPoint;
}
#endif

void UFortAnimNotify_TriggerGameplayAbility::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		FortPawn->TriggerAbilityFromAnimation(Animation, ApplicationTag, MontageSectionIfBlocked, bSetNextSectionIfBlocked, MontageSectionIfTargetInvalid);
	}
}
