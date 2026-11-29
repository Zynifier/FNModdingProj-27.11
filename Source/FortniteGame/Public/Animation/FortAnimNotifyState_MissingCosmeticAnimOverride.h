// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortCustomPartTypeEnum.h"
#include "Templates/SubclassOf.h"
#include "FortAnimNotifyState_MissingCosmeticAnimOverride.generated.h"

class UAnimInstance;
class UAnimSequence;

UCLASS(HideCategories=("Object"))
class UFortAnimNotifyState_MissingCosmeticAnimOverride : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

public:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_MissingCosmeticAnimOverride")
	TSubclassOf<UAnimInstance> RequiredAnimInstanceClass;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_MissingCosmeticAnimOverride")
	TEnumAsByte<EFortCustomPartType::Type> PartTypeToCheck;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_MissingCosmeticAnimOverride")
	TObjectPtr<UAnimSequence> UpperBodyOverride;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_MissingCosmeticAnimOverride")
	TObjectPtr<UAnimSequence> LowerBodyOverride;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_MissingCosmeticAnimOverride")
	TObjectPtr<UAnimSequence> LowerBodyInMotionOverride;

};

