// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_SwapEquippedItem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotify_SwapEquippedItem::UFortAnimNotify_SwapEquippedItem(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SwapId = FGuid::NewGuid();
	ForcedSwapState = EFortAppliedSwapItemAndVariantState::None;
}

void UFortAnimNotify_SwapEquippedItem::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		PlayerPawn->SwapPawnCosmeticItemAndVariant(SwapId, SwapData, true, ForcedSwapState);
	}
}
