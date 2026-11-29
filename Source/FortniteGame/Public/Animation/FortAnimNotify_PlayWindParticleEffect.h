// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify_PlayParticleEffect.h"
#include "FortAnimNotify_PlayWindParticleEffect.generated.h"

UCLASS(HideCategories=("Object", "Object", "Object"), meta=(DisplayName="Play Wind Particle Effect"))
class UFortAnimNotify_PlayWindParticleEffect : public UAnimNotify_PlayParticleEffect
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;

protected:
	virtual UParticleSystemComponent* SpawnParticleSystem(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;

};

