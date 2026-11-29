// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayReloadFX.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"
#include "Weapons/FortWeapon.h"

UFortAnimNotify_PlayReloadFX::UFortAnimNotify_PlayReloadFX()
{
	ReloadStage = EFortReloadFXState::ReloadStart;
}

void UFortAnimNotify_PlayReloadFX::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPawn* FortPawn = nullptr;
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (PlayerPawn && GFortPlayerPawnHighSignificanceThreshold <= PlayerPawn->GetSignificance())
	{
		FortPawn = PlayerPawn;
	}
	else
	{
		FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	}

	if (FortPawn && FortPawn->CurrentWeapon)
	{
		FortPawn->CurrentWeapon->PlayReloadFX(ReloadStage);
	}
}

void UFortAnimNotify_PlayReloadFX::SetReloadStage(EFortReloadFXState::Type InReloadStage) const
{
}
