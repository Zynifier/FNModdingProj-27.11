// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "FortAnimNotify_MeleeImpactPreview.generated.h"

UCLASS(HideCategories=("Object"), meta=(DisplayName="Melee Impact Preview"))
class UFortAnimNotify_MeleeImpactPreview : public UAnimNotify
{
	GENERATED_BODY()

public:
	UFortAnimNotify_MeleeImpactPreview();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

};

