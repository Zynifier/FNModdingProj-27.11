// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_RandomizeNextSection.h"
#include "Animation/AnimMontage.h"
#include "Animation/PlayerAnimInstances/FortPlayerAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "FrontEnd/FrontendAnimInstance.h"

#if WITH_EDITOR
bool UFortAnimNotifyState_RandomizeNextSection::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Animation && Animation->IsA(UAnimMontage::StaticClass());
}
#endif

void UFortAnimNotifyState_RandomizeNextSection::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	FFortAnimInput_RandomizeMontageSection* RandomizeInput = GetRandomizeMontageSectionInput(MeshComp);
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	if (!RandomizeInput || !AnimInstance || !Montage || RandomizeInput->CurrentAnimation == Animation)
	{
		return;
	}

	const int32 NumPotentialSections = SectionsToJumpTo.Num();
	if (ensureMsgf(NumPotentialSections > 0, TEXT("Montage [%s] has a RandomizeNextSection notify that needs entries in SectionsToJumpTo."), *GetNameSafe(Animation)))
	{
		const FDateTime Now = FDateTime::Now();
		const int32 RandomValue = Now.GetSecond() / 5 + Now.GetMinute() % 2;

		RandomizeInput->CurrentAnimation = Animation;
		RandomizeInput->CurrentSectionParamIndex = RandomValue % NumPotentialSections;

		const int32 NumLoops = (MaxLoopsBeforeChange - MinLoopsBeforeChange > 0) ? MinLoopsBeforeChange + RandomValue % (MaxLoopsBeforeChange - MinLoopsBeforeChange + 1) : MinLoopsBeforeChange;
		RandomizeInput->TimeUntilNextSectionChange = (float)NumLoops * TotalDuration - TotalDuration * 0.5f;
		RandomizeInput->MontageSectionName = AnimInstance->Montage_GetCurrentSection(Montage);
	}
}

void UFortAnimNotifyState_RandomizeNextSection::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	FFortAnimInput_RandomizeMontageSection* RandomizeInput = GetRandomizeMontageSectionInput(MeshComp);
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	if (!RandomizeInput || !AnimInstance || !Montage || RandomizeInput->CurrentAnimation != Animation)
	{
		return;
	}

	if (RandomizeInput->TimeUntilNextSectionChange > 0.0f)
	{
		RandomizeInput->TimeUntilNextSectionChange -= FrameDeltaTime;
		if (RandomizeInput->TimeUntilNextSectionChange <= 0.0f)
		{
			const FName NextSection = SectionsToJumpTo.IsValidIndex(RandomizeInput->CurrentSectionParamIndex) ? SectionsToJumpTo[RandomizeInput->CurrentSectionParamIndex] : NAME_None;
			if (NextSection != NAME_None)
			{
				AnimInstance->Montage_SetNextSection(RandomizeInput->MontageSectionName, NextSection, Montage);
			}
		}
	}
}

void UFortAnimNotifyState_RandomizeNextSection::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	FFortAnimInput_RandomizeMontageSection* RandomizeInput = GetRandomizeMontageSectionInput(MeshComp);
	UAnimInstance* AnimInstance = MeshComp ? MeshComp->GetAnimInstance() : nullptr;
	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);
	if (!RandomizeInput || !AnimInstance || !Montage || RandomizeInput->CurrentAnimation != Animation)
	{
		return;
	}

	RandomizeInput->CurrentAnimation = nullptr;
	if (MinLoopsBeforeChange > 0)
	{
		AnimInstance->Montage_SetNextSection(RandomizeInput->MontageSectionName, RandomizeInput->MontageSectionName, Montage);
	}
}

FFortAnimInput_RandomizeMontageSection* UFortAnimNotifyState_RandomizeNextSection::GetRandomizeMontageSectionInput(USkeletalMeshComponent* MeshComp)
{
	if (!MeshComp)
	{
		return nullptr;
	}

	if (UFortPlayerAnimInstance* PlayerAnimInstance = Cast<UFortPlayerAnimInstance>(MeshComp->GetAnimInstance()))
	{
		return &PlayerAnimInstance->RandomizeMontageSectionInput;
	}

	if (UFrontendAnimInstance* FrontendAnimInstance = Cast<UFrontendAnimInstance>(MeshComp->GetAnimInstance()))
	{
		return &FrontendAnimInstance->RandomizeMontageSectionInput;
	}

	return nullptr;
}
