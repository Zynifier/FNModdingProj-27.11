// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayWindParticleEffect.h"
#include "Components/SkeletalMeshComponent.h"
#include "Environment/FortWindManager.h"
#include "Particles/ParticleSystemComponent.h"

FString UFortAnimNotify_PlayWindParticleEffect::GetNotifyName_Implementation() const
{
	return TEXT("Wind: ") + Super::GetNotifyName_Implementation();
}

UParticleSystemComponent* UFortAnimNotify_PlayWindParticleEffect::SpawnParticleSystem(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	AFortWindManager* WindManager = AFortWindManager::GetWindManager(MeshComp);
	if (!WindManager)
	{
		return nullptr;
	}

	UParticleSystemComponent* ParticleSystemComponent = Super::SpawnParticleSystem(MeshComp, Animation);
	if (ParticleSystemComponent)
	{
		WindManager->AddWindParticleSystemComponent(ParticleSystemComponent);
	}

	return ParticleSystemComponent;
}
