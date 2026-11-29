// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Misc/Guid.h"
#include "Cosmetics/Variants/FortAppliedSwapItemAndVariantStateEnum.h"
#include "Cosmetics/Variants/FortCosmeticVariantTypes.h"
#include "FortAnimNotify_SwapEquippedItem.generated.h"

UCLASS(HideCategories=("Object"), meta=(DisplayName="Swap Equipped Item"))
class UFortAnimNotify_SwapEquippedItem : public UAnimNotify
{
	GENERATED_BODY()

public:
	UFortAnimNotify_SwapEquippedItem(const FObjectInitializer& ObjectInitializer);

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

public:
	UPROPERTY(EditAnywhere, AdvancedDisplay, Category="Swap")
	FGuid SwapId;

	UPROPERTY(EditAnywhere, Category="Swap")
	TArray<FFortSwapItemAndVariantData> SwapData;

	UPROPERTY(EditAnywhere, Category="Swap")
	EFortAppliedSwapItemAndVariantState ForcedSwapState;

};

