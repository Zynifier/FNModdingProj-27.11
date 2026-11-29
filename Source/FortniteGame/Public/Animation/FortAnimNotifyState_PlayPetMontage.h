// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_PlayPetMontage.generated.h"

class UPetSyncedDanceItemDefinition;

UCLASS(HideCategories=("Object"), meta=(DisplayName="Play Pet Montage"))
class UFortAnimNotifyState_PlayPetMontage : public UAnimNotifyState
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
#endif
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

public:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_PlayPetMontage")
	TObjectPtr<UPetSyncedDanceItemDefinition> PetDance;

};

