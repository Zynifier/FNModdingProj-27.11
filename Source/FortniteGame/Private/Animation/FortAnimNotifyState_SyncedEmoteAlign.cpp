// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_SyncedEmoteAlign.h"
#include "Animation/PlayerAnimInstances/FortPlayerAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotifyState_SyncedEmoteAlign::UFortAnimNotifyState_SyncedEmoteAlign(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	JointToAlign = NAME_None;
	JointToMove = NAME_None;
	MoveLimit = 65.0f;
}

FString UFortAnimNotifyState_SyncedEmoteAlign::GetNotifyName_Implementation() const
{
	return TEXT("SyncedEmoteAlign: ") + JointToAlign.ToString();
}

void UFortAnimNotifyState_SyncedEmoteAlign::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration)
{
	if (!MeshComp)
	{
		return;
	}

	if (UFortPlayerAnimInstance* PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(MeshComp->GetAnimInstance()))
	{
		PlayerAnimInstance->EmoteAnimOffset = FVector::ZeroVector;
	}
}

void UFortAnimNotifyState_SyncedEmoteAlign::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime)
{
	UFortPlayerAnimInstance* PlayerAnimInstance = nullptr;
	if (MeshComp)
	{
		AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
		if (PlayerPawn && PlayerPawn->GetNetMode() != NM_DedicatedServer)
		{
			PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(MeshComp->GetAnimInstance());
		}
	}

	if (PlayerAnimInstance)
	{
		FVector ActorOffset;
		FVector JointOffset;
		GetAlignmentOffsets(MeshComp, ActorOffset, JointOffset);
		PlayerAnimInstance->EmoteAnimOffset.Z = (float)FMath::Max((double)(float)-FMath::Abs(MoveLimit), FMath::Min(JointOffset.Z, 0.0));
	}
}

void UFortAnimNotifyState_SyncedEmoteAlign::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!MeshComp)
	{
		return;
	}

	if (UFortPlayerAnimInstance* PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(MeshComp->GetAnimInstance()))
	{
		PlayerAnimInstance->EmoteAnimOffset = FVector::ZeroVector;
	}
}

void UFortAnimNotifyState_SyncedEmoteAlign::GetAlignmentOffsets(USkeletalMeshComponent* MeshComp, FVector& OutActorOffset, FVector& OutJointOffset) const
{
	static const FName UseEmoteAnimOffsetCurveName(TEXT("UseEmoteAnimOffset"));

	UFortPlayerAnimInstance* PlayerAnimInstance = nullptr;
	AFortPlayerPawn* PlayerPawn = nullptr;
	if (MeshComp)
	{
		PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(MeshComp->GetAnimInstance());
		PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	}

	AFortPlayerPawn* PartnerPawn = PlayerPawn ? PlayerPawn->GetSyncedEmotePartner() : nullptr;
	USkeletalMeshComponent* PartnerMeshComp = PartnerPawn ? PartnerPawn->GetMesh() : nullptr;
	UFortPlayerAnimInstance* PartnerAnimInstance = PartnerMeshComp ? Cast<UFortPlayerAnimInstance>(PartnerMeshComp->GetAnimInstance()) : nullptr;

	if (!PlayerAnimInstance || !PlayerPawn || !PartnerPawn || !PartnerMeshComp || !PartnerAnimInstance)
	{
		OutActorOffset = FVector::ZeroVector;
		OutJointOffset = FVector::ZeroVector;
		return;
	}

	OutActorOffset = PartnerPawn->GetActorLocation() - PlayerPawn->GetActorLocation();

	const float AnimOffsetWeight = FMath::Clamp(PlayerAnimInstance->GetCurveValue(UseEmoteAnimOffsetCurveName), 0.0f, 1.0f);
	const float PartnerAnimOffsetWeight = FMath::Clamp(PartnerAnimInstance->GetCurveValue(UseEmoteAnimOffsetCurveName), 0.0f, 1.0f);

	const FVector PartnerJointLocation = PartnerMeshComp->GetBoneLocation(JointToAlign) - PartnerAnimOffsetWeight * PartnerAnimInstance->EmoteAnimOffset;
	const FVector JointLocation = MeshComp->GetBoneLocation(JointToAlign) - AnimOffsetWeight * PlayerAnimInstance->EmoteAnimOffset;
	OutJointOffset = PartnerJointLocation - JointLocation;
}
