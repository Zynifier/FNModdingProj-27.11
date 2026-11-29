// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_PlaySyncedPickaxeMontage.generated.h"

class AFortPlayerPawn;
class UAnimInstance;
class UAnimMontage;

UCLASS(HideCategories=("Object"), meta=(DisplayName="Play Synced Pickaxe Montage"))
class UFortAnimNotifyState_PlaySyncedPickaxeMontage : public UAnimNotifyState
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
#endif
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

private:
	static void PlaySyncedPickaxeMontages(AFortPlayerPawn* PlayerPawn, USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation);
	static void PlaySyncedWeaponMontage(UAnimInstance* AnimInstance, UAnimMontage* Montage, UAnimInstance* WeaponAnimInstance, UAnimMontage* WeaponMontage);

};

