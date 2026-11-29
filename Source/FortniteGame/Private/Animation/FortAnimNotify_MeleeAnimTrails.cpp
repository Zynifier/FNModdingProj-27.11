// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_MeleeAnimTrails.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotify_MeleeAnimTrails_Off::UFortAnimNotify_MeleeAnimTrails_Off()
{
}

void UFortAnimNotify_MeleeAnimTrails_Off::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (PlayerPawn && GFortPlayerPawnHighSignificanceThreshold <= PlayerPawn->GetSignificance())
	{
		PlayerPawn->AnimTrailsNotify(false);
	}
}

UFortAnimNotify_MeleeAnimTrails_On::UFortAnimNotify_MeleeAnimTrails_On()
{
}

void UFortAnimNotify_MeleeAnimTrails_On::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (PlayerPawn && GFortPlayerPawnHighSignificanceThreshold <= PlayerPawn->GetSignificance())
	{
		PlayerPawn->AnimTrailsNotify(true);
	}
}
