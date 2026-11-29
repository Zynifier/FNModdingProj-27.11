// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayEmojiItem.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Components/SkeletalMeshComponent.h"
#include "Cosmetics/FortEmojiPreviewComponent.h"
#include "Cosmetics/Items/AthenaEmojiItemDefinition.h"
#include "GameplayCueManager.h"
#include "NativeGameplayTags.h"
#include "Pawns/FortPawn.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_GameplayCue_Abilities_Emotes_PreviewEmoji, "GameplayCue.Abilities.Emotes.PreviewEmoji");

UFortAnimNotify_PlayEmojiItem::UFortAnimNotify_PlayEmojiItem()
{
}

void UFortAnimNotify_PlayEmojiItem::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn)
	{
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = FortPawn->GetAbilitySystemComponent())
	{
		const UAthenaEmojiItemDefinition* EmojiItemDefinition = nullptr;
		for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystemComponent->GetActivatableAbilities())
		{
			if (AbilitySpec.IsActive())
			{
				if (const UAthenaEmojiItemDefinition* SourceEmoji = Cast<UAthenaEmojiItemDefinition>(AbilitySpec.SourceObject.Get()))
				{
					EmojiItemDefinition = SourceEmoji;
				}
			}
		}

		if (EmojiItemDefinition)
		{
			FGameplayCueParameters CueParameters;
			CueParameters.SourceObject = EmojiItemDefinition;
			CueParameters.Instigator = FortPawn;
			AbilitySystemComponent->ExecuteGameplayCue(EmojiItemDefinition->GetEmojiGameplayCueTag(), CueParameters);
		}
	}
	else if (UFortEmojiPreviewComponent* EmojiPreviewComponent = FortPawn->FindComponentByClass<UFortEmojiPreviewComponent>())
	{
		if (const UAthenaEmojiItemDefinition* PreviewEmoji = EmojiPreviewComponent->ConsumePreviewEmoji())
		{
			FGameplayCueParameters CueParameters;
			CueParameters.SourceObject = PreviewEmoji;
			UAbilitySystemGlobals::Get().GetGameplayCueManager()->HandleGameplayCue(FortPawn, TAG_GameplayCue_Abilities_Emotes_PreviewEmoji, EGameplayCueEvent::Executed, CueParameters);
		}
	}
}
