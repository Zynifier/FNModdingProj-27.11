// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_OverrideWeaponAnimSet.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

void UFortAnimNotifyState_OverrideWeaponAnimSet::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (PlayerPawn && PlayerPawn->GetLocalRole() != ROLE_Authority)
	{
		PlayerPawn->SetWeaponOverrideAnimSet(WeaponOverrideAnimSet);
	}
}

void UFortAnimNotifyState_OverrideWeaponAnimSet::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (PlayerPawn && PlayerPawn->GetLocalRole() != ROLE_Authority)
	{
		PlayerPawn->ClearWeaponOverrideAnimSet();
	}
}
