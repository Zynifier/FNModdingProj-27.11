// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_SyncedEmoteAlign.generated.h"

UCLASS(HideCategories=("Object"))
class UFortAnimNotifyState_SyncedEmoteAlign : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UFortAnimNotifyState_SyncedEmoteAlign(const FObjectInitializer& ObjectInitializer);

	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;

private:
	void GetAlignmentOffsets(USkeletalMeshComponent* MeshComp, FVector& OutActorOffset, FVector& OutJointOffset) const;

public:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_SyncedEmoteAlign")
	FName JointToAlign;

	UPROPERTY(VisibleAnywhere, Category="FortAnimNotifyState_SyncedEmoteAlign")
	FName JointToMove;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_SyncedEmoteAlign")
	float MoveLimit;

};

