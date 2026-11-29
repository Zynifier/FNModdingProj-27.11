// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayEffectTypes.h"
#include "FortAnimNotifyState_HideCharacterPartsByTag.generated.h"

UCLASS(HideCategories=("Object"))
class UFortAnimNotifyState_HideCharacterPartsByTag : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;

private:
	void SetPartsVisibility(USkeletalMeshComponent* MeshComp, bool bVisible) const;

public:
	UPROPERTY(EditAnywhere, Category="Hide Character Parts by Tag")
	FGameplayTagRequirements PartRequirements;

};

