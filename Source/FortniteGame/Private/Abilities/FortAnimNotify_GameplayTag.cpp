// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotify_GameplayTag.h"
#include "Animation/AnimMontage.h"
#include "Animation/FortBaseAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

UFortAnimNotifyState_GameplayTag::UFortAnimNotifyState_GameplayTag()
{
}

FString UFortAnimNotifyState_GameplayTag::GetNotifyName_Implementation() const
{
	return TEXT("GameplayTagWindow");
}

#if WITH_EDITOR
bool UFortAnimNotifyState_GameplayTag::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Animation && Animation->IsA(UAnimMontage::StaticClass());
}
#endif

void UFortAnimNotifyState_GameplayTag::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp)
	{
		if (UFortBaseAnimInstance* FortAnimInstance = Cast<UFortBaseAnimInstance>(MeshComp->GetAnimInstance()))
		{
			FortAnimInstance->OnGameplayTagNotifyBegin.Broadcast(Animation, NotifyTag);
		}
	}
}

void UFortAnimNotifyState_GameplayTag::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp)
	{
		if (UFortBaseAnimInstance* FortAnimInstance = Cast<UFortBaseAnimInstance>(MeshComp->GetAnimInstance()))
		{
			FortAnimInstance->OnGameplayTagNotifyEnd.Broadcast(Animation, NotifyTag);
		}
	}
}

UFortAnimNotify_GameplayTag::UFortAnimNotify_GameplayTag()
{
}

FString UFortAnimNotify_GameplayTag::GetNotifyName_Implementation() const
{
	return TEXT("GameplayTag");
}

#if WITH_EDITOR
bool UFortAnimNotify_GameplayTag::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Animation && Animation->IsA(UAnimMontage::StaticClass());
}
#endif

void UFortAnimNotify_GameplayTag::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MeshComp)
	{
		if (UFortBaseAnimInstance* FortAnimInstance = Cast<UFortBaseAnimInstance>(MeshComp->GetAnimInstance()))
		{
			FortAnimInstance->OnGameplayTagNotifyBegin.Broadcast(Animation, NotifyTag);
		}

		if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
		{
			FortPawn->HandleAnimNotifyGameplayTag(Animation, NotifyTag);
		}
	}
}
