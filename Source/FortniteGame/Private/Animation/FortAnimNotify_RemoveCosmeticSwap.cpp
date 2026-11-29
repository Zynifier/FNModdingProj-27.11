// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_RemoveCosmeticSwap.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

void UFortAnimNotify_RemoveCosmeticSwap::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (!PlayerPawn)
	{
		return;
	}

	for (const FGuid& SwapId : SwapIds)
	{
		if (SwapId.IsValid())
		{
			PlayerPawn->DisableCosmeticSwap(SwapId);
		}
	}
}
