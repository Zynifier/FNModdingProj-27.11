// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_HideCharacterPartsByTag.h"
#include "Components/SkeletalMeshComponent.h"
#include "Customization/CustomCharacterPart.h"
#include "Pawns/FortPlayerPawn.h"

FString UFortAnimNotifyState_HideCharacterPartsByTag::GetNotifyName_Implementation() const
{
	return TEXT("Hide Character Parts by Tag");
}

void UFortAnimNotifyState_HideCharacterPartsByTag::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration)
{
	SetPartsVisibility(MeshComp, false);
}

void UFortAnimNotifyState_HideCharacterPartsByTag::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	SetPartsVisibility(MeshComp, true);
}

void UFortAnimNotifyState_HideCharacterPartsByTag::SetPartsVisibility(USkeletalMeshComponent* MeshComp, bool bVisible) const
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

	for (int32 PartIndex = 0; PartIndex < EFortCustomPartType::NumTypes; ++PartIndex)
	{
		const EFortCustomPartType::Type PartType = (EFortCustomPartType::Type)PartIndex;
		if (UCustomCharacterPart* CharacterPart = PlayerPawn->GetCharacterPartForType(PartType, false, true))
		{
			const FGameplayTagContainer PartTags = CharacterPart->GameplayTags;
			if (PartRequirements.RequirementsMet(PartTags))
			{
				PlayerPawn->SetCharacterPartVisibility(PartType, bVisible, true);
			}
		}
	}
}
