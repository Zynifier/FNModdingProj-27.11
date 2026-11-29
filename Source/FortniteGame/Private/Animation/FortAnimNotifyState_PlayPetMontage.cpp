// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_PlayPetMontage.h"
#include "Animation/AnimMontage.h"
#include "Athena/FortPlayerPet.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

#if WITH_EDITOR
bool UFortAnimNotifyState_PlayPetMontage::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Cast<UAnimMontage>(Animation) != nullptr;
}
#endif

void UFortAnimNotifyState_PlayPetMontage::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (!PlayerPawn)
	{
		return;
	}

	AFortPlayerPet* PlayerPet = PlayerPawn->GetCosmeticPetInstance();
	if (PlayerPet && Animation)
	{
		if (UAnimMontage* Montage = Cast<UAnimMontage>(Animation))
		{
			PlayerPet->PlaySyncedPetMontage(Montage, PetDance);
		}
	}
}

void UFortAnimNotifyState_PlayPetMontage::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		if (AFortPlayerPet* PlayerPet = PlayerPawn->GetCosmeticPetInstance())
		{
			PlayerPet->StopSyncedPetMontage();
		}
	}
}
