// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_MeleeImpactPreview.h"
#include "Athena/FortPlayerPawnAthena.h"
#include "Athena/FortWeaponPickaxeAthena.h"
#include "Athena/FortWeaponPickaxeDualWieldAthena.h"
#include "Components/SkeletalMeshComponent.h"
#include "CosmeticDataComponent.h"
#include "CosmeticProperty_Common.h"
#include "Cosmetics/Items/AthenaPickaxeItemDefinition.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_CosmeticData_Pickaxe, "CosmeticData.Pickaxe");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Cosmetics_Pickaxe_ImpactFXOffset, "Cosmetics.Pickaxe.ImpactFXOffset");

UFortAnimNotify_MeleeImpactPreview::UFortAnimNotify_MeleeImpactPreview()
{
}

void UFortAnimNotify_MeleeImpactPreview::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawnAthena* PlayerPawn = Cast<AFortPlayerPawnAthena>(MeshComp->GetOwner());
	if (!PlayerPawn)
	{
		return;
	}

	AFortWeaponPickaxeAthena* Pickaxe = Cast<AFortWeaponPickaxeAthena>(PlayerPawn->CurrentlyAttachedWeapon);
	if (!Pickaxe || !Pickaxe->CachedCosmeticItemDefinition)
	{
		return;
	}

	TOptional<FVector> DualWieldImpactOffset;
	if (AFortWeaponPickaxeDualWieldAthena* DualWieldPickaxe = Cast<AFortWeaponPickaxeDualWieldAthena>(Pickaxe))
	{
		DualWieldImpactOffset = DualWieldPickaxe->GetImpactFXPreviewOffsetOverride();
	}

	FVector ImpactOffset;
	if (const FCosmeticProperty_Vector* ImpactOffsetProperty = Pickaxe->CosmeticDataComponent->FindProperty<FCosmeticProperty_Vector>(TAG_CosmeticData_Pickaxe, TAG_Cosmetics_Pickaxe_ImpactFXOffset))
	{
		ImpactOffset = ImpactOffsetProperty->Value;
	}
	else if (DualWieldImpactOffset.IsSet())
	{
		ImpactOffset = DualWieldImpactOffset.GetValue();
	}
	else
	{
		ImpactOffset = Pickaxe->CachedCosmeticItemDefinition->PickaxeImpactFXPreviewOffset;
	}

	USceneComponent* PickaxeRoot = Pickaxe->GetRootComponent();
	const FTransform& PickaxeTransform = PickaxeRoot ? PickaxeRoot->GetComponentTransform() : FTransform::Identity;
	const FVector ImpactLocation = PickaxeTransform.TransformPosition(ImpactOffset);
	const FVector ImpactNormal = -(PickaxeRoot ? PickaxeRoot->GetRightVector() : FVector::RightVector);

	const FHitResult ImpactHit(nullptr, nullptr, ImpactLocation, ImpactNormal);
	Pickaxe->PlayImpactFXPreview(ImpactHit, SurfaceType5);
}
