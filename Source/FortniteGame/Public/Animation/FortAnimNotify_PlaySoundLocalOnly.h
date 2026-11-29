// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify_PlaySound.h"
#include "FortAnimNotify_PlaySoundLocalOnly.generated.h"

UCLASS(HideCategories=("Object", "Object", "Object"), meta=(DisplayName="Play Sound Local Only"))
class UFortAnimNotify_PlaySoundLocalOnly : public UAnimNotify_PlaySound
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

};

