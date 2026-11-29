// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/AnimNotifyState_SetCapsuleSize.h"
#include "Components/SkeletalMeshComponent.h"
#include "DynamicCapsuleComponent.h"
#include "GameFramework/Character.h"

UAnimNotifyState_SetCapsuleSize::UAnimNotifyState_SetCapsuleSize(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	TargetCapsuleRadius = 42.0f;
	TargetCapsuleHalfHeight = 88.0f;
	bAdjustRelativeMeshHeight = false;
	TargetRelativeMeshHeight = 0.0f;
}

FString UAnimNotifyState_SetCapsuleSize::GetNotifyName_Implementation() const
{
	return TEXT("Set Capsule Size");
}

void UAnimNotifyState_SetCapsuleSize::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	ACharacter* Character = Cast<ACharacter>(MeshComp->GetOwner());
	if (!Character || Character->bClientUpdating)
	{
		return;
	}

	if (UDynamicCapsuleComponent* DynamicCapsuleComponent = Character->FindComponentByClass<UDynamicCapsuleComponent>())
	{
		if (bAdjustRelativeMeshHeight)
		{
			DynamicCapsuleComponent->ApplyDynamicCapsuleWithLocationAdjust(CapsuleSizeTag, TargetCapsuleRadius, TargetCapsuleHalfHeight, TargetRelativeMeshHeight);
		}
		else
		{
			double RelativeMeshHeight = 0.0;
			if (DynamicCapsuleComponent->CharacterMesh.IsValid())
			{
				RelativeMeshHeight = DynamicCapsuleComponent->CharacterMesh.Get()->GetRelativeLocation().Z;
			}

			DynamicCapsuleComponent->ApplyDynamicCapsuleWithLocationAdjust(CapsuleSizeTag, TargetCapsuleRadius, TargetCapsuleHalfHeight, RelativeMeshHeight);
		}
	}
}

void UAnimNotifyState_SetCapsuleSize::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (AActor* Owner = MeshComp->GetOwner())
	{
		if (UDynamicCapsuleComponent* DynamicCapsuleComponent = Owner->FindComponentByClass<UDynamicCapsuleComponent>())
		{
			DynamicCapsuleComponent->RemoveDynamicCapsule(CapsuleSizeTag);
		}
	}
}
