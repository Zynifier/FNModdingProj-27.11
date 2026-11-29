// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_EmoteRetargeting.h"
#include "Animation/PlayerAnimInstances/FortPlayerAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "FrontEnd/FrontendAnimInstance.h"

void UFortAnimNotifyState_EmoteRetargeting::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	const EFortPlayerAnimBodyType BodyType = GetAnimBodyType(MeshComp);

	const FEmoteRetargetingNotifyParameters* Parameters = EmoteParameters.FindByPredicate([BodyType](const FEmoteRetargetingNotifyParameters& Entry)
	{
		return Entry.BodyTypeToAffect == BodyType || Entry.BodyTypeToAffect == EFortPlayerAnimBodyType::All;
	});

	if (!Parameters || !MeshComp)
	{
		return;
	}

	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (UFortPlayerAnimInstance* PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(AnimInstance))
	{
		PlayerAnimInstance->HandIKInput.SetHandIKOverrideTypes(Parameters->LeftHandIK, Parameters->RightHandIK);
	}
	else if (UFrontendAnimInstance* FrontendAnimInstance = Cast<UFrontendAnimInstance>(AnimInstance))
	{
		FrontendAnimInstance->HandIKInput.SetHandIKOverrideTypes(Parameters->LeftHandIK, Parameters->RightHandIK);
	}
}

void UFortAnimNotifyState_EmoteRetargeting::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	const EFortPlayerAnimBodyType BodyType = GetAnimBodyType(MeshComp);

	const FEmoteRetargetingNotifyParameters* Parameters = EmoteParameters.FindByPredicate([BodyType](const FEmoteRetargetingNotifyParameters& Entry)
	{
		return Entry.BodyTypeToAffect == BodyType || Entry.BodyTypeToAffect == EFortPlayerAnimBodyType::All;
	});

	if (!Parameters || !MeshComp)
	{
		return;
	}

	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (UFortPlayerAnimInstance* PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(AnimInstance))
	{
		PlayerAnimInstance->HandIKInput.SetHandIKOverrideTypes(EFortHandIKOverrideType::UseDefault, EFortHandIKOverrideType::UseDefault);
	}
	else if (UFrontendAnimInstance* FrontendAnimInstance = Cast<UFrontendAnimInstance>(AnimInstance))
	{
		FrontendAnimInstance->HandIKInput.SetHandIKOverrideTypes(EFortHandIKOverrideType::UseDefault, EFortHandIKOverrideType::UseDefault);
	}
}

EFortPlayerAnimBodyType UFortAnimNotifyState_EmoteRetargeting::GetAnimBodyType(USkeletalMeshComponent* MeshComp)
{
	UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
	if (UFortPlayerAnimInstance* PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(AnimInstance))
	{
		return PlayerAnimInstance->AnimBodyType;
	}

	if (UFrontendAnimInstance* FrontendAnimInstance = Cast<UFrontendAnimInstance>(AnimInstance))
	{
		return FrontendAnimInstance->AnimBodyType;
	}

	return EFortPlayerAnimBodyType::Small;
}
