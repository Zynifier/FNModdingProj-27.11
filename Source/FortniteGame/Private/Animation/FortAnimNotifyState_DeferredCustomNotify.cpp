// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_DeferredCustomNotify.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"

FString UFortAnimNotifyState_DeferredCustomNotify::GetNotifyName_Implementation() const
{
	if (NotifyName != NAME_None)
	{
		return NotifyName.ToString() + TEXT(" (Deferred)");
	}

	return Super::GetNotifyName_Implementation();
}

void UFortAnimNotifyState_DeferredCustomNotify::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	UAnimInstance* AnimInstance = (NotifyName != NAME_None && MeshComp) ? MeshComp->GetAnimInstance() : nullptr;
	if (AnimInstance)
	{
		FAnimNotifyEvent NotifyEvent;
		NotifyEvent.NotifyName = NotifyName;
		AnimInstance->TriggerSingleAnimNotify(&NotifyEvent);
	}
}
