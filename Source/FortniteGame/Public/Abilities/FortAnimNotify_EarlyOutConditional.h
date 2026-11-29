// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "GameplayTagContainer.h"
#include "FortAnimNotify_EarlyOutConditional.generated.h"

UCLASS(HideCategories=("Object", "Object"), meta=(DisplayName="Early-Out Conditional Window"))
class UFortAnimNotifyState_EarlyOutConditional : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UFortAnimNotifyState_EarlyOutConditional();

	virtual FString GetNotifyName_Implementation() const override;
#if WITH_EDITOR
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
#endif
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;

protected:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_EarlyOutConditional")
	FGameplayTagContainer TagList;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_EarlyOutConditional")
	bool bApplyBlendOutTimeOverride;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_EarlyOutConditional", meta=(EditCondition="bApplyBlendOutTimeOverride"))
	float BlendOutTimeOverride;

};

