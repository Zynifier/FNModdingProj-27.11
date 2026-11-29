// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_PlaySyncedMontage.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Athena/FortPlayerPet.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"
#include "SkeletalMeshComponentBudgeted.h"
#include "Weapons/FortWeapon.h"

#if WITH_EDITOR
bool UFortAnimNotifyState_PlaySyncedMontage::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Cast<UAnimMontage>(Animation) != nullptr;
}
#endif

void UFortAnimNotifyState_PlaySyncedMontage::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		for (const FSyncedMontageParams& MontageParams : MontageParamsList)
		{
			PlaySyncedMontage(MontageParams, PlayerPawn, MeshComp, Animation);
		}
	}
}

void UFortAnimNotifyState_PlaySyncedMontage::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		for (const FSyncedMontageParams& MontageParams : MontageParamsList)
		{
			UAnimInstance* TargetAnimInstance = GetTargetAnimInstance(MontageParams, PlayerPawn);
			if (TargetAnimInstance && !TargetAnimInstance->Montage_IsPlaying(MontageParams.SyncedMontage))
			{
				PlaySyncedMontage(MontageParams, PlayerPawn, MeshComp, Animation);
			}
		}
	}
}

void UFortAnimNotifyState_PlaySyncedMontage::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		for (const FSyncedMontageParams& MontageParams : MontageParamsList)
		{
			if (UAnimInstance* TargetAnimInstance = GetTargetAnimInstance(MontageParams, PlayerPawn))
			{
				TargetAnimInstance->Montage_Stop(MontageParams.MontageStopBlendTime, MontageParams.SyncedMontage);
			}
		}
	}
}

UAnimInstance* UFortAnimNotifyState_PlaySyncedMontage::GetTargetAnimInstance(FSyncedMontageParams MontageParams, AFortPlayerPawn* PlayerPawn)
{
	switch (MontageParams.MontageTarget)
	{
	case EMontageSyncTargetType::Pet:
		if (AFortPlayerPet* PlayerPet = PlayerPawn->GetCosmeticPetInstance())
		{
			if (PlayerPet->PetMesh)
			{
				return PlayerPet->PetMesh->GetAnimInstance();
			}
		}
		break;

	case EMontageSyncTargetType::CustomPartType:
		if (USkeletalMeshComponent* PartMeshComponent = PlayerPawn->GetSkeletalMeshForPartType(MontageParams.PartType))
		{
			return PartMeshComponent->GetAnimInstance();
		}
		break;

	case EMontageSyncTargetType::Weapon:
		if (PlayerPawn->CurrentWeapon)
		{
			return PlayerPawn->CurrentWeapon->GetWeaponAnimInstance();
		}
		break;
	}

	return nullptr;
}

void UFortAnimNotifyState_PlaySyncedMontage::PlaySyncedMontage(FSyncedMontageParams MontageParams, AFortPlayerPawn* PlayerPawn, USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	UAnimInstance* TargetAnimInstance = GetTargetAnimInstance(MontageParams, PlayerPawn);
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (!TargetAnimInstance || !AnimInstance)
	{
		return;
	}

	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	if (!MontageParams.SyncedMontage || !Montage)
	{
		return;
	}

	if (MontageParams.bSyncMontage || MontageParams.SyncedMontage->GetPlayLength() == Montage->GetPlayLength())
	{
		if (FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(Montage))
		{
			if (TargetAnimInstance->Montage_Play(MontageParams.SyncedMontage) > 0.0f)
			{
				if (FAnimMontageInstance* SyncedMontageInstance = TargetAnimInstance->GetActiveInstanceForMontage(MontageParams.SyncedMontage))
				{
					SyncedMontageInstance->MontageSync_Follow(MontageInstance);
				}
			}
		}
	}
}
