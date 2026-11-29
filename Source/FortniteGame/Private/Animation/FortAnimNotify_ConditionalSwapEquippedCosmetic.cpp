// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_ConditionalSwapEquippedCosmetic.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

#if WITH_EDITOR
void UFortAnimNotifyState_ConditionalSwapEquippedCosmetic::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UFortAnimNotifyState_ConditionalSwapEquippedCosmetic, Swaps))
	{
		for (FFortCosmeticDependentSwapData& Swap : Swaps)
		{
			if (!Swap.SwapId.IsValid())
			{
				Swap.SwapId = FGuid::NewGuid();
			}
		}
	}
}
#endif

void UFortAnimNotifyState_ConditionalSwapEquippedCosmetic::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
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

	const FFortAthenaLoadout& Loadout = PlayerPawn->GetPawnCosmeticLoadout(bCheckBaseLoadout, true);
	for (const FFortCosmeticDependentSwapData& Swap : Swaps)
	{
		if (Swap.AreRequirementsMet(Loadout))
		{
			if (Swap.ForcedSwapState != EFortAppliedSwapItemAndVariantState::Inactive || Swap.SwapData.Num() != 0)
			{
				PlayerPawn->SwapPawnCosmeticItemAndVariant(Swap.SwapId, Swap.SwapData, true, Swap.ForcedSwapState);
			}
			else
			{
				PlayerPawn->DisableCosmeticSwap(Swap.SwapId);
			}
		}
	}
}

#if WITH_EDITOR
void UFortAnimNotify_ConditionalSwapEquippedCosmetic::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UFortAnimNotify_ConditionalSwapEquippedCosmetic, Swaps))
	{
		for (FFortCosmeticDependentSwapData& Swap : Swaps)
		{
			if (!Swap.SwapId.IsValid())
			{
				Swap.SwapId = FGuid::NewGuid();
			}
		}
	}
}
#endif

void UFortAnimNotify_ConditionalSwapEquippedCosmetic::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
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

	const FFortAthenaLoadout& Loadout = PlayerPawn->GetPawnCosmeticLoadout(bCheckBaseLoadout, true);
	for (const FFortCosmeticDependentSwapData& Swap : Swaps)
	{
		if (Swap.AreRequirementsMet(Loadout))
		{
			if (Swap.ForcedSwapState != EFortAppliedSwapItemAndVariantState::Inactive || Swap.SwapData.Num() != 0)
			{
				PlayerPawn->SwapPawnCosmeticItemAndVariant(Swap.SwapId, Swap.SwapData, true, Swap.ForcedSwapState);
			}
			else
			{
				PlayerPawn->DisableCosmeticSwap(Swap.SwapId);
			}
		}
	}
}
