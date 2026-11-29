// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotify_EarlyOutConditional.h"
#include "AbilitySystemComponent.h"
#include "Abilities/FortAbilitySystemInterface.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

UFortAnimNotifyState_EarlyOutConditional::UFortAnimNotifyState_EarlyOutConditional()
{
	bApplyBlendOutTimeOverride = false;
	BlendOutTimeOverride = -1.0f;
}

FString UFortAnimNotifyState_EarlyOutConditional::GetNotifyName_Implementation() const
{
	return TEXT("Early-Out Conditional Window");
}

#if WITH_EDITOR
bool UFortAnimNotifyState_EarlyOutConditional::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return Animation && Animation->IsA(UAnimMontage::StaticClass());
}
#endif

void UFortAnimNotifyState_EarlyOutConditional::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	NotifyTick(MeshComp, Animation, 0.0f, EventReference);
}

void UFortAnimNotifyState_EarlyOutConditional::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	if (!MeshComp || !Animation)
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn)
	{
		return;
	}

	IFortAbilitySystemInterface* AbilitySystemInterface = Cast<IFortAbilitySystemInterface>(FortPawn);
	UAbilitySystemComponent* AbilitySystemComponent = AbilitySystemInterface ? AbilitySystemInterface->GetAbilitySystemComponent() : nullptr;
	if (AbilitySystemComponent && AbilitySystemComponent->HasAnyMatchingGameplayTags(TagList) && Animation->IsA(UAnimMontage::StaticClass()))
	{
		UAnimInstance* AnimInstance = MeshComp->GetAnimInstance();
		if (AnimInstance && AnimInstance->GetActiveInstanceForMontage(Cast<UAnimMontage>(Animation)))
		{
			AbilitySystemComponent->CurrentMontageStop(bApplyBlendOutTimeOverride ? BlendOutTimeOverride : -1.0f);
		}
	}
}
