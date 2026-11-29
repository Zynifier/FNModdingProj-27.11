// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_RandomizeNextSection.generated.h"

struct FFortAnimInput_RandomizeMontageSection;

UCLASS(HideCategories=("Object"))
class UFortAnimNotifyState_RandomizeNextSection : public UAnimNotifyState
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
#endif
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

private:
	static FFortAnimInput_RandomizeMontageSection* GetRandomizeMontageSectionInput(USkeletalMeshComponent* MeshComp);

public:
	UPROPERTY(EditAnywhere, Category="RandomizeNextSection")
	int32 MinLoopsBeforeChange;

	UPROPERTY(EditAnywhere, Category="RandomizeNextSection")
	int32 MaxLoopsBeforeChange;

	UPROPERTY(EditAnywhere, Category="RandomizeNextSection")
	TArray<FName> SectionsToJumpTo;

};

