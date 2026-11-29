// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_PlaySyncedPickaxeMontage.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Athena/FortWeaponPickaxeAthena.h"
#include "Athena/FortWeaponPickaxeDualWieldAthena.h"
#include "Components/SkeletalMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Pawns/FortPlayerPawn.h"
#include "SkeletalMeshComponentBudgeted.h"

static bool GFortRollbackResyncPickaxeMontageOnTick = true;
static FAutoConsoleVariableRef CVarFortRollbackResyncPickaxeMontageOnTick(
	TEXT("Fort.Rollback.ResyncPickaxeMontageOnTick"),
	GFortRollbackResyncPickaxeMontageOnTick,
	TEXT("There is an issue where restarting the Pickaxe swing montage during a previous Pickaxe swing montage's final blend-out causes the synced Pickaxe weapon montage to stop playing, and does not resume playing until the montage is finally finished (and restarted). Fix is to ensure that the Pickaxe swing montage is playing during every frame. The check is simple and we simply start playback if it's not happening. \nOriginal Ticket(s) : [FORT-602265].\nTask to clean this up: FORT-637147 Category: (SyncedPickaxe)"),
	ECVF_Default);

#if WITH_EDITOR
bool UFortAnimNotifyState_PlaySyncedPickaxeMontage::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Cast<UAnimMontage>(Animation) != nullptr;
}
#endif

void UFortAnimNotifyState_PlaySyncedPickaxeMontage::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		PlaySyncedPickaxeMontages(PlayerPawn, MeshComp, Animation);
	}
}

void UFortAnimNotifyState_PlaySyncedPickaxeMontage::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (GFortRollbackResyncPickaxeMontageOnTick && MeshComp)
	{
		if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
		{
			PlaySyncedPickaxeMontages(PlayerPawn, MeshComp, Animation);
		}
	}
}

void UFortAnimNotifyState_PlaySyncedPickaxeMontage::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (!PlayerPawn || !PlayerPawn->CurrentWeapon)
	{
		return;
	}

	if (AFortWeaponPickaxeAthena* Pickaxe = Cast<AFortWeaponPickaxeAthena>(PlayerPawn->CurrentWeapon))
	{
		UAnimInstance* WeaponAnimInstance = Pickaxe->WeaponMesh ? Pickaxe->WeaponMesh->GetAnimInstance() : nullptr;
		UAnimMontage* WeaponMontage = Pickaxe->PickaxeHarvestingMontage;
		if (WeaponAnimInstance && WeaponMontage)
		{
			if (FAnimMontageInstance* WeaponMontageInstance = WeaponAnimInstance->GetActiveInstanceForMontage(WeaponMontage))
			{
				WeaponMontageInstance->Stop(FAlphaBlend(0.2f));
			}
		}
	}

	if (PlayerPawn->CurrentWeapon)
	{
		if (AFortWeaponPickaxeDualWieldAthena* DualWieldPickaxe = Cast<AFortWeaponPickaxeDualWieldAthena>(PlayerPawn->CurrentWeapon))
		{
			UAnimInstance* OffhandAnimInstance = DualWieldPickaxe->WeaponMeshOffhand ? DualWieldPickaxe->WeaponMeshOffhand->GetAnimInstance() : nullptr;
			UAnimMontage* OffhandMontage = DualWieldPickaxe->PickaxeOffhandHarvestingMontage;
			if (OffhandAnimInstance && OffhandMontage)
			{
				if (FAnimMontageInstance* OffhandMontageInstance = OffhandAnimInstance->GetActiveInstanceForMontage(OffhandMontage))
				{
					OffhandMontageInstance->Stop(FAlphaBlend(0.2f));
				}
			}
		}
	}
}

void UFortAnimNotifyState_PlaySyncedPickaxeMontage::PlaySyncedPickaxeMontages(AFortPlayerPawn* PlayerPawn, USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!PlayerPawn || !PlayerPawn->CurrentWeapon)
	{
		return;
	}

	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);

	bool bIsMontagePlaying = false;
	if (AnimInstance)
	{
		FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(Montage);
		bIsMontagePlaying = Montage && MontageInstance;
	}

	if (PlayerPawn->CurrentWeapon)
	{
		if (AFortWeaponPickaxeAthena* Pickaxe = Cast<AFortWeaponPickaxeAthena>(PlayerPawn->CurrentWeapon))
		{
			UAnimInstance* WeaponAnimInstance = Pickaxe->WeaponMesh ? Pickaxe->WeaponMesh->GetAnimInstance() : nullptr;
			UAnimMontage* WeaponMontage = Pickaxe->PickaxeHarvestingMontage;
			if (!GFortRollbackResyncPickaxeMontageOnTick)
			{
				PlaySyncedWeaponMontage(AnimInstance, Montage, WeaponAnimInstance, WeaponMontage);
			}
			else
			{
				FAnimMontageInstance* WeaponMontageInstance = WeaponAnimInstance ? WeaponAnimInstance->GetActiveInstanceForMontage(WeaponMontage) : nullptr;
				if (bIsMontagePlaying && WeaponAnimInstance && WeaponMontage && !WeaponMontageInstance)
				{
					PlaySyncedWeaponMontage(AnimInstance, Montage, WeaponAnimInstance, WeaponMontage);
				}
			}
		}
	}

	if (PlayerPawn->CurrentWeapon)
	{
		if (AFortWeaponPickaxeDualWieldAthena* DualWieldPickaxe = Cast<AFortWeaponPickaxeDualWieldAthena>(PlayerPawn->CurrentWeapon))
		{
			UAnimInstance* OffhandAnimInstance = DualWieldPickaxe->WeaponMeshOffhand ? DualWieldPickaxe->WeaponMeshOffhand->GetAnimInstance() : nullptr;
			UAnimMontage* OffhandMontage = DualWieldPickaxe->PickaxeOffhandHarvestingMontage;
			if (!GFortRollbackResyncPickaxeMontageOnTick)
			{
				PlaySyncedWeaponMontage(AnimInstance, Montage, OffhandAnimInstance, OffhandMontage);
			}
			else
			{
				FAnimMontageInstance* OffhandMontageInstance = OffhandAnimInstance ? OffhandAnimInstance->GetActiveInstanceForMontage(OffhandMontage) : nullptr;
				if (bIsMontagePlaying && OffhandAnimInstance && OffhandMontage && !OffhandMontageInstance)
				{
					PlaySyncedWeaponMontage(AnimInstance, Montage, OffhandAnimInstance, OffhandMontage);
				}
			}
		}
	}
}

void UFortAnimNotifyState_PlaySyncedPickaxeMontage::PlaySyncedWeaponMontage(UAnimInstance* AnimInstance, UAnimMontage* Montage, UAnimInstance* WeaponAnimInstance, UAnimMontage* WeaponMontage)
{
	if (!WeaponAnimInstance || !WeaponMontage || !AnimInstance || !Montage)
	{
		return;
	}

	WeaponAnimInstance->Montage_Play(WeaponMontage);

	FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(Montage);
	FAnimMontageInstance* WeaponMontageInstance = WeaponAnimInstance->GetActiveInstanceForMontage(WeaponMontage);
	if (MontageInstance && WeaponMontageInstance)
	{
		WeaponMontageInstance->MontageSync_Follow(MontageInstance);
	}
}
