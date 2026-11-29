// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_TimedNiagaraVariantEffect.h"
#include "Athena/FortPlayerPawnAthena.h"
#include "Components/SkeletalMeshComponent.h"
#include "Cosmetics/Items/AthenaCosmeticItemDefinition.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"

UFXSystemComponent* UFortAnimNotifyState_TimedNiagaraEffectVariant::SpawnEffect(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) const
{
	if (!ValidateParameters(MeshComp))
	{
		return nullptr;
	}

	const bool bHasVariants = CosmeticDefContainingVariants && CosmeticDefContainingVariants->HasVariants();
	UFXSystemComponent* FXSystemComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(Template, MeshComp, SocketName, LocationOffset, RotationOffset, EAttachLocation::KeepRelativeOffset, bHasVariants ? false : bDestroyAtEnd, !bHasVariants);

	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	if (bHasVariants && FXSystemComponent)
	{
		ApplyVariantsToEffect(FXSystemComponent, CosmeticDefContainingVariants, Owner, !bDestroyAtEnd, GetFName());
	}

	AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(Owner);
	if (bAddToPawnHightlightSet && FXSystemComponent && PlayerPawn)
	{
		PlayerPawn->AddComponentToPawnHighlightSet(FXSystemComponent);
	}

	return FXSystemComponent;
}

void UFortAnimNotifyState_TimedNiagaraEffectVariant::ApplyVariantsToEffect(UFXSystemComponent* FXSystemComponent, UAthenaCosmeticItemDefinition* CosmeticDef, AActor* Owner, bool bAutoDestroy, FName NotifyName)
{
	if (!FXSystemComponent || !CosmeticDef || !Owner)
	{
		return;
	}

	if (UNiagaraComponent* NiagaraComponent = Cast<UNiagaraComponent>(FXSystemComponent))
	{
		NiagaraComponent->SetAutoDestroy(bAutoDestroy);
		NiagaraComponent->Activate(true);
	}
}

UFXSystemComponent* UFortAnimNotifyState_TimedNiagaraEffectVariantAdvanced::SpawnEffect(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) const
{
	if (!ValidateParameters(MeshComp))
	{
		return nullptr;
	}

	const bool bHasVariants = CosmeticDefContainingVariants && CosmeticDefContainingVariants->HasVariants();
	UFXSystemComponent* FXSystemComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(Template, MeshComp, SocketName, LocationOffset, RotationOffset, EAttachLocation::KeepRelativeOffset, bHasVariants ? false : bDestroyAtEnd, !bHasVariants);

	AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
	if (bHasVariants && FXSystemComponent)
	{
		UFortAnimNotifyState_TimedNiagaraEffectVariant::ApplyVariantsToEffect(FXSystemComponent, CosmeticDefContainingVariants, Owner, !bDestroyAtEnd, GetFName());
	}

	AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(Owner);
	if (bAddToPawnHightlightSet && FXSystemComponent && PlayerPawn)
	{
		PlayerPawn->AddComponentToPawnHighlightSet(FXSystemComponent);
	}

	return FXSystemComponent;
}
