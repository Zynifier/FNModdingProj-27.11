// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Animation/FortAnimTypes.h"
#include "FortAnimNotifyState_EmoteRetargeting.generated.h"

USTRUCT(BlueprintType)
struct FEmoteRetargetingNotifyParameters
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category="EmoteRetargeting")
	EFortPlayerAnimBodyType BodyTypeToAffect;

	UPROPERTY(EditAnywhere, Category="EmoteRetargeting")
	EFortHandIKOverrideType LeftHandIK;

	UPROPERTY(EditAnywhere, Category="EmoteRetargeting")
	EFortHandIKOverrideType RightHandIK;

};

UCLASS(HideCategories=("Object"))
class UFortAnimNotifyState_EmoteRetargeting : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

private:
	static EFortPlayerAnimBodyType GetAnimBodyType(USkeletalMeshComponent* MeshComp);

public:
	UPROPERTY(EditAnywhere, Category="EmoteRetargeting")
	TArray<FEmoteRetargetingNotifyParameters> EmoteParameters;

};

