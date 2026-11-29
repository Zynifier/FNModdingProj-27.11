// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_HideBoneSets.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

FString UFortAnimNotifyState_HideBoneSets::GetNotifyName_Implementation() const
{
	return TEXT("Hide Bone Sets");
}

void UFortAnimNotifyState_HideBoneSets::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (IsValid(PlayerPawn))
	{
		PlayerPawn->SetBoneSetsHidden(BoneSetTags, true);
	}
}

void UFortAnimNotifyState_HideBoneSets::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (IsValid(PlayerPawn))
	{
		PlayerPawn->SetBoneSetsHidden(BoneSetTags, false);
	}
}
