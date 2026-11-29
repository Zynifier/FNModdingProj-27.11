// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayNiagaraVariantEffect.h"
#include "Animation/FortAnimNotifyState_TimedNiagaraVariantEffect.h"
#include "Athena/FortPlayerPawnAthena.h"
#include "Components/SkeletalMeshComponent.h"
#include "Particles/ParticleSystemComponent.h"

UFXSystemComponent* UFortAnimNotify_PlayNiagaraEffectVariant::SpawnEffect(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	UFXSystemComponent* FXSystemComponent = Super::SpawnEffect(MeshComp, Animation);

	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	UFortAnimNotifyState_TimedNiagaraEffectVariant::ApplyVariantsToEffect(FXSystemComponent, CosmeticDefContainingVariants, Owner, true, NAME_None);

	AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(Owner);
	if (bAddToPawnHighlightSet && FXSystemComponent && PlayerPawn)
	{
		PlayerPawn->AddComponentToPawnHighlightSet(FXSystemComponent);
	}

	return FXSystemComponent;
}
