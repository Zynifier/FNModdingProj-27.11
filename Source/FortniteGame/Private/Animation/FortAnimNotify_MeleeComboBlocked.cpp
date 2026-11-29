// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_MeleeComboBlocked.h"
#include "Athena/FortPlayerPawnAthena.h"
#include "Components/SkeletalMeshComponent.h"

UFortAnimNotify_MeleeComboBlocked::UFortAnimNotify_MeleeComboBlocked()
{
}

void UFortAnimNotify_MeleeComboBlocked::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(MeshComp->GetOwner());
	if (PlayerPawn && PlayerPawn->IsLocallyControlled())
	{
		PlayerPawn->OnMeleeComboBlocked();
	}
}
