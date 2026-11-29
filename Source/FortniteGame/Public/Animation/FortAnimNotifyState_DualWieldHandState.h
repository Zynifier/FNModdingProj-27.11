// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Athena/FortWeaponPickaxeDualWieldAthena.h"
#include "FortAnimNotifyState_DualWieldHandState.generated.h"

UCLASS(HideCategories=("Object"))
class UFortAnimNotifyState_DualWieldHandState : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	UFortAnimNotifyState_DualWieldHandState(const FObjectInitializer& ObjectInitializer);

	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual FLinearColor GetEditorColor() override;

public:
	UPROPERTY(EditAnywhere, Category="WeaponState")
	EFortDualWieldSwingState EnterWeaponState;

	UPROPERTY(EditAnywhere, Category="WeaponState")
	EFortDualWieldSwingState ExitWeaponState;

};

