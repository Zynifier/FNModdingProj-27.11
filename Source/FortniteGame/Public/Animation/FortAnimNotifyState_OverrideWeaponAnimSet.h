// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_OverrideWeaponAnimSet.generated.h"

class UFortWeaponAnimSet;

UCLASS(HideCategories=("Object"), meta=(DisplayName="Override Weapon AnimSet"))
class UFortAnimNotifyState_OverrideWeaponAnimSet : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

public:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_OverrideWeaponAnimSet")
	TObjectPtr<UFortWeaponAnimSet> WeaponOverrideAnimSet;

};

