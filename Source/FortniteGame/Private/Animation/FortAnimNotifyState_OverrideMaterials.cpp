// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_OverrideMaterials.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

void UFortAnimNotifyState_OverrideMaterials::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (AActor* Owner = MeshComp->GetOwner())
	{
		TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents;
		Owner->GetComponents(PrimitiveComponents);

		for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
		{
			if (PrimitiveComponent)
			{
				ApplyMaterialOverrides(PrimitiveComponent);
			}
		}
	}
}

void UFortAnimNotifyState_OverrideMaterials::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	if (AActor* Owner = MeshComp->GetOwner())
	{
		TInlineComponentArray<UPrimitiveComponent*> PrimitiveComponents;
		Owner->GetComponents(PrimitiveComponents);

		for (UPrimitiveComponent* PrimitiveComponent : PrimitiveComponents)
		{
			if (PrimitiveComponent)
			{
				RemoveMaterialOverrides(PrimitiveComponent);
			}
		}
	}
}

void UFortAnimNotifyState_OverrideMaterials::ApplyMaterialOverrides(UPrimitiveComponent* PrimitiveComponent) const
{
	for (const FFortAnimNotifyMaterialOverride_MaterialPair& MaterialOverride : MaterialOverrides)
	{
		TArray<int32> ReplacedIndices;
		if (MaterialOverride.TargetMaterial && MaterialOverride.OverrideMaterial)
		{
			ReplacedIndices = ReplaceMaterial(PrimitiveComponent, MaterialOverride.TargetMaterial, MaterialOverride.OverrideMaterial);
		}

		if (ReplacedIndices.Num() > 0)
		{
			for (const FFortAnimNotifyMaterialOverride_ScalarParameter& Parameter : BeginParameters)
			{
				ApplyScalarParameter(Parameter, PrimitiveComponent, ReplacedIndices);
			}
		}
	}
}

void UFortAnimNotifyState_OverrideMaterials::RemoveMaterialOverrides(UPrimitiveComponent* PrimitiveComponent) const
{
	for (const FFortAnimNotifyMaterialOverride_MaterialPair& MaterialOverride : MaterialOverrides)
	{
		TArray<int32> ReplacedIndices;
		if (MaterialOverride.TargetMaterial && MaterialOverride.OverrideMaterial)
		{
			ReplacedIndices = ReplaceMaterial(PrimitiveComponent, MaterialOverride.OverrideMaterial, MaterialOverride.TargetMaterial);
		}

		if (ReplacedIndices.Num() > 0)
		{
			for (const FFortAnimNotifyMaterialOverride_ScalarParameter& Parameter : EndParameters)
			{
				ApplyScalarParameter(Parameter, PrimitiveComponent, ReplacedIndices);
			}
		}
	}
}

TArray<int32> UFortAnimNotifyState_OverrideMaterials::ReplaceMaterial(UPrimitiveComponent* PrimitiveComponent, UMaterialInterface* FromMaterial, UMaterialInterface* ToMaterial)
{
	TArray<int32> ReplacedIndices;

	for (int32 MaterialIndex = 0; MaterialIndex < PrimitiveComponent->GetNumMaterials(); ++MaterialIndex)
	{
		UMaterialInterface* Material = PrimitiveComponent->GetMaterial(MaterialIndex);
		if (UMaterialInstanceDynamic* MaterialInstanceDynamic = Cast<UMaterialInstanceDynamic>(Material))
		{
			Material = MaterialInstanceDynamic->Parent;
		}

		if (Material == FromMaterial)
		{
			PrimitiveComponent->CreateDynamicMaterialInstance(MaterialIndex, ToMaterial);
			ReplacedIndices.Add(MaterialIndex);
		}
	}

	return ReplacedIndices;
}

void UFortAnimNotifyState_OverrideMaterials::ApplyScalarParameter(const FFortAnimNotifyMaterialOverride_ScalarParameter& Parameter, UPrimitiveComponent* PrimitiveComponent, TConstArrayView<int32> MaterialIndices)
{
	for (const int32 MaterialIndex : MaterialIndices)
	{
		UMaterialInterface* Material = PrimitiveComponent->GetMaterial(MaterialIndex);
		if (Material && DoesParameterTargetMaterial(Parameter, Material))
		{
			UMaterialInstanceDynamic* MaterialInstanceDynamic = Cast<UMaterialInstanceDynamic>(Material);
			if (!MaterialInstanceDynamic)
			{
				MaterialInstanceDynamic = PrimitiveComponent->CreateDynamicMaterialInstance(MaterialIndex, Material);
			}

			MaterialInstanceDynamic->SetScalarParameterValue(Parameter.ParameterName, Parameter.ParameterValue);
		}
	}
}

bool UFortAnimNotifyState_OverrideMaterials::DoesParameterTargetMaterial(const FFortAnimNotifyMaterialOverride_ScalarParameter& Parameter, UMaterialInterface* Material)
{
	if (UMaterialInstanceDynamic* MaterialInstanceDynamic = Cast<UMaterialInstanceDynamic>(Material))
	{
		Material = MaterialInstanceDynamic->Parent;
	}

	if (!Material)
	{
		return false;
	}

	for (const TSoftObjectPtr<UMaterialInterface>& TargetMaterial : Parameter.TargetMaterials)
	{
		if (TargetMaterial.Get() == Material)
		{
			return true;
		}
	}

	return false;
}
