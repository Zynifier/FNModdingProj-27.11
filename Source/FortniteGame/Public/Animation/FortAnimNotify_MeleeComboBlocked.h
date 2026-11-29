// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "FortAnimNotify_MeleeComboBlocked.generated.h"

UCLASS(HideCategories=("Object", "Object"), meta=(DisplayName="Melee Combo Blocked"))
class UFortAnimNotify_MeleeComboBlocked : public UAnimNotify
{
	GENERATED_BODY()

public:
	UFortAnimNotify_MeleeComboBlocked();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

};

