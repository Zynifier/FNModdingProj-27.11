// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "FortAnimNotifyState_OverrideMaterials.generated.h"

class UMaterialInterface;
class UPrimitiveComponent;

USTRUCT()
struct FFortAnimNotifyMaterialOverride_MaterialPair
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyMaterialOverride_MaterialPair")
	TObjectPtr<UMaterialInterface> TargetMaterial;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyMaterialOverride_MaterialPair")
	TObjectPtr<UMaterialInterface> OverrideMaterial;

};

USTRUCT()
struct FFortAnimNotifyMaterialOverride_ScalarParameter
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyMaterialOverride_ScalarParameter")
	TArray<TSoftObjectPtr<UMaterialInterface>> TargetMaterials;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyMaterialOverride_ScalarParameter")
	FName ParameterName;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyMaterialOverride_ScalarParameter")
	float ParameterValue;

};

UCLASS(MinimalAPI, BlueprintType, Blueprintable, HideCategories=("Object"), meta=(DisplayName="Override Materials"))
class UFortAnimNotifyState_OverrideMaterials : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

private:
	void ApplyMaterialOverrides(UPrimitiveComponent* PrimitiveComponent) const;
	void RemoveMaterialOverrides(UPrimitiveComponent* PrimitiveComponent) const;
	static TArray<int32> ReplaceMaterial(UPrimitiveComponent* PrimitiveComponent, UMaterialInterface* FromMaterial, UMaterialInterface* ToMaterial);
	static void ApplyScalarParameter(const FFortAnimNotifyMaterialOverride_ScalarParameter& Parameter, UPrimitiveComponent* PrimitiveComponent, TConstArrayView<int32> MaterialIndices);
	static bool DoesParameterTargetMaterial(const FFortAnimNotifyMaterialOverride_ScalarParameter& Parameter, UMaterialInterface* Material);

private:
	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_OverrideMaterials")
	TArray<FFortAnimNotifyMaterialOverride_MaterialPair> MaterialOverrides;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_OverrideMaterials")
	TArray<FFortAnimNotifyMaterialOverride_ScalarParameter> BeginParameters;

	UPROPERTY(EditAnywhere, Category="FortAnimNotifyState_OverrideMaterials")
	TArray<FFortAnimNotifyMaterialOverride_ScalarParameter> EndParameters;

};

