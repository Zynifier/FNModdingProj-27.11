// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortAnimNotify_ApplyGliderSwaps.h"
#include "Components/SkeletalMeshComponent.h"
#include "HAL/IConsoleManager.h"
#include "Pawns/FortPlayerPawn.h"

static bool GFortRollbackCosmeticLocalGlider = true;
static FAutoConsoleVariableRef CVarFortRollbackCosmeticLocalGlider(
	TEXT("Fort.Rollback.CosmeticLocalGlider"),
	GFortRollbackCosmeticLocalGlider,
	TEXT("New Code: Will prevent the Local Client from initiating a Cosmetic Swap until the Server is ready to Call it.\nOld Code: Would cause the Local Replicated Variables to be out of Sync with the Server and temporarily apply the wrong variants/overrides until the Server caught up. \nOriginal Ticket(s) : [FORT-618488].\nTask to clean this up: FORT-653216 Category: (Cosmetics)"),
	ECVF_Default);

void UFortAnimNotify_StartGliderSwaps::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		PlayerPawn->ServerStartGliderSwap();
		if (!GFortRollbackCosmeticLocalGlider)
		{
			PlayerPawn->StartGliderSwaps();
		}
	}
}

void UFortAnimNotify_StopGliderSwaps::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		PlayerPawn->ServerStopGliderSwap();
		if (!GFortRollbackCosmeticLocalGlider)
		{
			PlayerPawn->StopGliderSwaps();
		}
	}
}
