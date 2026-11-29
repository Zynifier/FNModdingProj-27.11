// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_HeldObjectEquip.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/FortHeldObjectComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotify_HeldObjectEquip::UFortAnimNotify_HeldObjectEquip(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(196, 142, 255, 255);
#endif
}

void UFortAnimNotify_HeldObjectEquip::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (!PlayerPawn || PlayerPawn->GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	if (AActor* HeldObject = PlayerPawn->GetHeldObject())
	{
		if (UFortHeldObjectComponent* HeldObjectComponent = HeldObject->FindComponentByClass<UFortHeldObjectComponent>())
		{
			HeldObjectComponent->OnEquipAnimNotify();
		}
	}
}
