// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "FortAnimNotify_HeldObjectEquip.generated.h"

UCLASS(HideCategories=("Object"), meta=(DisplayName="Held Object Equip"))
class UFortAnimNotify_HeldObjectEquip : public UAnimNotify
{
	GENERATED_BODY()

public:
	UFortAnimNotify_HeldObjectEquip(const FObjectInitializer& ObjectInitializer);

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

};

