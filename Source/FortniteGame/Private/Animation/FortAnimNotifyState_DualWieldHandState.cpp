// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_DualWieldHandState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotifyState_DualWieldHandState::UFortAnimNotifyState_DualWieldHandState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	EnterWeaponState = EFortDualWieldSwingState::MainHand;
	ExitWeaponState = EFortDualWieldSwingState::None;
}

FString UFortAnimNotifyState_DualWieldHandState::GetNotifyName_Implementation() const
{
	return StaticEnum<EFortDualWieldSwingState>()->GetNameStringByValue((int64)EnterWeaponState);
}

void UFortAnimNotifyState_DualWieldHandState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (PlayerPawn && PlayerPawn->CurrentWeapon)
	{
		if (AFortWeaponPickaxeDualWieldAthena* DualWieldPickaxe = Cast<AFortWeaponPickaxeDualWieldAthena>(PlayerPawn->CurrentWeapon))
		{
			DualWieldPickaxe->SetAnimNotifySwingState(EnterWeaponState);
		}
	}
}

void UFortAnimNotifyState_DualWieldHandState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (PlayerPawn && PlayerPawn->CurrentWeapon)
	{
		if (AFortWeaponPickaxeDualWieldAthena* DualWieldPickaxe = Cast<AFortWeaponPickaxeDualWieldAthena>(PlayerPawn->CurrentWeapon))
		{
			DualWieldPickaxe->SetAnimNotifySwingState(ExitWeaponState);
		}
	}
}

FLinearColor UFortAnimNotifyState_DualWieldHandState::GetEditorColor()
{
	const TMap<EFortDualWieldSwingState, FLinearColor> SwingStateColors =
	{
		{ EFortDualWieldSwingState::MainHand, FLinearColor(FColor(0, 255, 255)) },
		{ EFortDualWieldSwingState::OffHand, FLinearColor(FColor(46, 204, 113)) },
		{ EFortDualWieldSwingState::BothHands, FLinearColor(FColor(243, 156, 18)) },
		{ EFortDualWieldSwingState::None, FLinearColor::Gray },
	};

	const FLinearColor* SwingStateColor = SwingStateColors.Find(EnterWeaponState);
	return SwingStateColor ? *SwingStateColor : FLinearColor::Gray;
}
