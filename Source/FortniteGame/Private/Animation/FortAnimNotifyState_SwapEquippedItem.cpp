// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_SwapEquippedItem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotifyState_SwapEquippedItem::UFortAnimNotifyState_SwapEquippedItem(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SwapId = FGuid::NewGuid();
	ForcedSwapState = EFortAppliedSwapItemAndVariantState::None;
}

void UFortAnimNotifyState_SwapEquippedItem::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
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
