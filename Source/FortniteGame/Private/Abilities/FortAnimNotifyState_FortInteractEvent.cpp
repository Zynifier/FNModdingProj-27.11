// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotifyState_FortInteractEvent.h"
#include "Components/SkeletalMeshComponent.h"
#include "FortInteractInterface.h"

FString UFortAnimNotifyState_FortInteractEvent::GetNotifyName_Implementation() const
{
	return TEXT("FortInteractEvent");
}

#if WITH_EDITOR
void UFortAnimNotifyState_FortInteractEvent::OnAnimNotifyCreatedInEditor(FAnimNotifyEvent& ContainingAnimNotifyEvent)
{
	ContainingAnimNotifyEvent.MontageTickType = EMontageNotifyTickType::BranchingPoint;
}
#endif

void UFortAnimNotifyState_FortInteractEvent::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AActor* MeshOwner = MeshComp->GetOwner())
		{
			if (ensure(MeshOwner->Implements<UFortInteractInterface>()))
			{
				IFortInteractInterface::Execute_OnFortInteractAnimNotifyBegin(MeshOwner, MeshComp, Animation, NotifyStateName, TotalDuration, EventReference);
			}
		}
	}

	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UFortAnimNotifyState_FortInteractEvent::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (MeshComp)
	{
		if (AActor* MeshOwner = MeshComp->GetOwner())
		{
			if (ensure(MeshOwner->Implements<UFortInteractInterface>()))
			{
				IFortInteractInterface::Execute_OnFortInteractAnimNotifyEnd(MeshOwner, MeshComp, Animation, NotifyStateName, EventReference);
			}
		}
	}

	Super::NotifyEnd(MeshComp, Animation, EventReference);
}
