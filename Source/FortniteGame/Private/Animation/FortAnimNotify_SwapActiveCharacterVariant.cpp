// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_SwapActiveCharacterVariant.h"
#include "AI/FortAthenaAIBotController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Items/FortItemDefinition.h"
#include "Pawns/FortPlayerPawn.h"
#include "Player/FortPlayerController.h"
#include "Player/FortPlayerState.h"
#include "UI/FrontEnd/FortPlayerControllerFrontEnd.h"

void UFortAnimNotify_SwapActiveCharacterVariant::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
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

	AFortPlayerController* PlayerController = Cast<AFortPlayerController>(PlayerPawn->GetController());
	AFortAthenaAIBotController* BotController = Cast<AFortAthenaAIBotController>(PlayerPawn->GetController());
	AFortPlayerPawn* PreviewPawn = nullptr;
	AFortPlayerState* PlayerState = Cast<AFortPlayerState>(PlayerPawn->GetPlayerState());

	if (!PlayerController)
	{
		PlayerController = Cast<AFortPlayerControllerFrontEnd>(PlayerPawn->GetWorld()->GetFirstPlayerController());
		PreviewPawn = PlayerPawn;

		if (!PlayerController && !PlayerState && !BotController)
		{
			return;
		}
	}

	UFortItemDefinition* ItemDefinition = VariantToSwapTo.ItemVariantIsUsedFor;
	if (!ItemDefinition)
	{
		return;
	}

	if (PlayerState && PlayerPawn->GetLocalRole() != ROLE_Authority)
	{
		PlayerState->ChangeActiveVariantForCosmeticItem(FName(*ItemDefinition->GetPersistentName()), VariantToSwapTo.VariantChannelTag, VariantToSwapTo.ActiveVariantTag, PreviewPawn);
		PlayerPawn->OnRep_BaseCosmeticLoadout();
	}
	else if (PlayerController)
	{
		PlayerController->ChangeActiveVariantForCosmeticItem(FName(*ItemDefinition->GetPersistentName()), VariantToSwapTo.VariantChannelTag, VariantToSwapTo.ActiveVariantTag, PreviewPawn);
	}
	else if (BotController)
	{
		BotController->ChangeActiveVariantForCosmeticItem(FName(*ItemDefinition->GetPersistentName()), VariantToSwapTo.VariantChannelTag, VariantToSwapTo.ActiveVariantTag);
	}
}
