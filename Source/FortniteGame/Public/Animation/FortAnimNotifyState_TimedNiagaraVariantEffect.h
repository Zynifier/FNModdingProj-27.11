// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AnimNotifyState_TimedNiagaraEffect.h"
#include "FortAnimNotifyState_TimedNiagaraVariantEffect.generated.h"

class AActor;
class UAthenaCosmeticItemDefinition;

UCLASS(BlueprintType, Blueprintable, HideCategories=("Object"), meta=(DisplayName="Variant Aware Timed Niagara Effect"))
class UFortAnimNotifyState_TimedNiagaraEffectVariant : public UAnimNotifyState_TimedNiagaraEffect
{
	GENERATED_BODY()

public:
	static void ApplyVariantsToEffect(UFXSystemComponent* FXSystemComponent, UAthenaCosmeticItemDefinition* CosmeticDef, AActor* Owner, bool bAutoDestroy, FName NotifyName);

protected:
	virtual UFXSystemComponent* SpawnEffect(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) const override;

private:
	UPROPERTY(EditAnywhere, Category="NiagaraSystem")
	TObjectPtr<UAthenaCosmeticItemDefinition> CosmeticDefContainingVariants;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_TimedNiagaraEffectVariant")
	bool bAddToPawnHightlightSet;

};

UCLASS(BlueprintType, Blueprintable, HideCategories=("Object"), meta=(DisplayName="Advanced Variant Aware Timed Niagara Effect"))
class UFortAnimNotifyState_TimedNiagaraEffectVariantAdvanced : public UAnimNotifyState_TimedNiagaraEffectAdvanced
{
	GENERATED_BODY()

protected:
	virtual UFXSystemComponent* SpawnEffect(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) const override;

private:
	UPROPERTY(EditAnywhere, Category="NiagaraSystem")
	TObjectPtr<UAthenaCosmeticItemDefinition> CosmeticDefContainingVariants;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_TimedNiagaraEffectVariantAdvanced")
	bool bAddToPawnHightlightSet;

};

