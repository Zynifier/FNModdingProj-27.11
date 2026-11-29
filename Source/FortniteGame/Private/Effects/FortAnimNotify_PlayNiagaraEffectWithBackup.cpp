// Copyright Epic Games, Inc. All Rights Reserved.

#include "Effects/FortAnimNotify_PlayNiagaraEffectWithBackup.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"

UFXSystemComponent* UFortAnimNotify_PlayNiagaraEffectWithBackup::SpawnEffect(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (UFortNiagaraGameplayLibrary::IsNiagaraEffectEnabled(Type, Template))
	{
		return Super::SpawnEffect(MeshComp, Animation);
	}

	if (!BackupTemplate || BackupTemplate->IsImmortal())
	{
		return nullptr;
	}

	if (Attached)
	{
		return UGameplayStatics::SpawnEmitterAttached(BackupTemplate, MeshComp, SocketName, LocationOffset, RotationOffset, Scale, EAttachLocation::KeepRelativeOffset, true, EPSCPoolMethod::None, true);
	}

	const FTransform MeshTransform = MeshComp->GetSocketTransform(SocketName);
	FTransform SpawnTransform;
	SpawnTransform.SetLocation(MeshTransform.TransformPosition(LocationOffset));
	SpawnTransform.SetRotation(MeshTransform.GetRotation() * RotationOffsetQuat);
	SpawnTransform.SetScale3D(Scale);
	return UGameplayStatics::SpawnEmitterAtLocation(MeshComp->GetWorld(), BackupTemplate, SpawnTransform, true, EPSCPoolMethod::None, true);
}
