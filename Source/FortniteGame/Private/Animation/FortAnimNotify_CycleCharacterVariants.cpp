// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_CycleCharacterVariants.h"
#include "AI/FortAthenaAIBotController.h"
#include "Components/SkeletalMeshComponent.h"
#include "Cosmetics/FortCosmeticLoadout.h"
#include "Cosmetics/Items/AthenaCharmItemDefinition.h"
#include "Cosmetics/Items/AthenaCosmeticItemDefinition.h"
#include "Cosmetics/Items/AthenaItemWrapDefinition.h"
#include "Engine/World.h"
#include "Pawns/FortPlayerPawn.h"
#include "Player/FortPlayerController.h"
#include "Player/FortPlayerState.h"
#include "UI/FrontEnd/FortPlayerControllerFrontEnd.h"
#include "UObject/UnrealType.h"

FString UFortAnimNotify_CycleCharacterVariants::GetNotifyName_Implementation() const
{
	return TEXT("Swap Variant +");
}

void UFortAnimNotify_CycleCharacterVariants::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner()))
	{
		CycleCharacterVariants(PlayerPawn, TransitionData);
	}
}

void UFortAnimNotify_CycleCharacterVariants::CycleCharacterVariants(AFortPlayerPawn* PlayerPawn, const TArray<FFortCosmeticVariantSwapData>& TransitionData)
{
	if (!PlayerPawn || !PlayerPawn->CheckAndUpdateLoadoutChangeSync())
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
	}

	if ((!PlayerState && !PlayerController && !BotController) || TransitionData.Num() <= 0)
	{
		return;
	}

	FFortAthenaLoadout Loadout = PlayerPawn->GetPawnCosmeticLoadout(false, true);

	TArray<UAthenaCosmeticItemDefinition*> LoadoutItems;
	for (TFieldIterator<FObjectPropertyBase> PropertyIt(FFortAthenaLoadout::StaticStruct()); PropertyIt; ++PropertyIt)
	{
		if (UAthenaCosmeticItemDefinition* LoadoutItem = Cast<UAthenaCosmeticItemDefinition>(PropertyIt->GetObjectPropertyValue_InContainer(&Loadout)))
		{
			LoadoutItems.Add(LoadoutItem);
		}
	}

	LoadoutItems.Append(Loadout.ItemWraps);
	LoadoutItems.Append(Loadout.Charms);

	const bool bIsStandalone = PlayerPawn->GetNetMode() == NM_Standalone;
	if (bIsStandalone)
	{
		for (const FFortCosmeticVariantSwapData& SwapData : TransitionData)
		{
			if (UAthenaCosmeticItemDefinition* ItemToManage = SwapData.ItemToManage.Get())
			{
				TArray<FMcpVariantChannelInfo> DefaultVariants;
				ItemToManage->GetDefaultVariantChannels(DefaultVariants);

				for (const FMcpVariantChannelInfo& DefaultVariant : DefaultVariants)
				{
					const bool bHasChannel = Loadout.CharacterVariantChannels.ContainsByPredicate([DefaultVariant](const FMcpVariantChannelInfo& ExistingVariant)
					{
						return ExistingVariant.ItemVariantIsUsedFor == DefaultVariant.ItemVariantIsUsedFor && ExistingVariant.VariantChannelTag == DefaultVariant.VariantChannelTag;
					});

					if (!bHasChannel)
					{
						Loadout.CharacterVariantChannels.Add(DefaultVariant);
					}
				}
			}
		}
	}

	for (const FFortCosmeticVariantSwapData& SwapData : TransitionData)
	{
		UAthenaCosmeticItemDefinition* ItemToManage = SwapData.ItemToManage.Get();
		if (!ItemToManage)
		{
			continue;
		}

		if (!LoadoutItems.Contains(ItemToManage) && !bIsStandalone)
		{
			continue;
		}

		const TArray<FMcpVariantChannelInfo> ActiveVariants = Loadout.CharacterVariantChannels.FilterByPredicate([ItemToManage](const FMcpVariantChannelInfo& VariantInfo)
		{
			return VariantInfo.ItemVariantIsUsedFor == ItemToManage;
		});

		TArray<FGameplayTag> ChangedChannels;
		for (const FMcpVariantChannelInfo& ActiveVariant : ActiveVariants)
		{
			const FFortCosmeticVariantTransition* Transition = SwapData.Transitions.FindByPredicate([ActiveVariant](const FFortCosmeticVariantTransition& VariantTransition)
			{
				return VariantTransition.ChannelWithin == ActiveVariant.VariantChannelTag && VariantTransition.VariantFrom == ActiveVariant.ActiveVariantTag;
			});

			if (!Transition || ChangedChannels.Contains(Transition->ChannelWithin))
			{
				continue;
			}

			ChangedChannels.Add(Transition->ChannelWithin);

			if (PlayerState && PlayerPawn->GetLocalRole() != ROLE_Authority)
			{
				PlayerState->ChangeActiveVariantForCosmeticItem(FName(*ItemToManage->GetPersistentName()), Transition->ChannelWithin, Transition->VariantTo, PreviewPawn);
			}
			else if (PlayerController && PlayerPawn->GetLocalRole() == ROLE_Authority)
			{
				PlayerController->ChangeActiveVariantForCosmeticItem(FName(*ItemToManage->GetPersistentName()), Transition->ChannelWithin, Transition->VariantTo, PreviewPawn);
			}
			else if (BotController && PlayerPawn->GetLocalRole() == ROLE_Authority)
			{
				BotController->ChangeActiveVariantForCosmeticItem(FName(*ItemToManage->GetPersistentName()), Transition->ChannelWithin, Transition->VariantTo);
			}

			if (PlayerPawn->GetNetMode() != NM_DedicatedServer)
			{
				PlayerPawn->OnRep_BaseCosmeticLoadout();
			}
		}
	}
}
