// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortAnimNotify_Mantis.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "FortMantisPawnComponent.h"
#include "Pawns/FortPawn.h"

UFortAnimNotifyState_Mantis::UFortAnimNotifyState_Mantis()
{
	MantisNotifyWindow = EFortMantisNotifyWindow::Invalid;
	MantisNotifyTag = FGameplayTag::EmptyTag;
	TranslationWarpLimit = 0.0f;
	RotationRateWarpRule = EFortMantisNotifyRotationWarpRateRule::Snap;
	bWarpRotation = true;
	bWarpTranslation = true;
}

FString UFortAnimNotifyState_Mantis::GetNotifyName_Implementation() const
{
	return FString::Printf(TEXT("Mantis(%s)"), *StaticEnum<EFortMantisNotifyWindow>()->GetDisplayNameTextByValue((int64)MantisNotifyWindow).ToString());
}

void UFortAnimNotifyState_Mantis::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MantisNotifyWindow == EFortMantisNotifyWindow::Invalid)
	{
		UE_LOG(LogMantis, Error, TEXT("FortAnimNotifyState_Mantis on [%s] has an invalid MantisNotifyWindow."), *GetNameSafe(Animation));
		return;
	}

	if (!MeshComp)
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn)
	{
		return;
	}

	if (UFortMantisPawnComponent* MantisPawnComponent = UFortMantisPawnComponent::FindMantisPawnComponent(FortPawn))
	{
		if (MantisPawnComponent->IsPlayingTechniqueAnimation(Animation))
		{
			MantisPawnComponent->BeginNotifyWindow(this, EventReference);
		}
	}
}

void UFortAnimNotifyState_Mantis::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MantisNotifyWindow == EFortMantisNotifyWindow::Invalid || !MeshComp)
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn)
	{
		return;
	}

	if (UFortMantisPawnComponent* MantisPawnComponent = UFortMantisPawnComponent::FindMantisPawnComponent(FortPawn))
	{
		if (MantisPawnComponent->IsPlayingTechniqueAnimation(Animation))
		{
			MantisPawnComponent->EndNotifyWindow(this, EventReference);
		}
	}
}

FLinearColor UFortAnimNotifyState_Mantis::GetEditorColor()
{
	switch (MantisNotifyWindow)
	{
	case EFortMantisNotifyWindow::Invalid:
		return FLinearColor::Gray;
	case EFortMantisNotifyWindow::Input:
		return FLinearColor::Yellow;
	case EFortMantisNotifyWindow::Execution:
		return FLinearColor::Green;
	case EFortMantisNotifyWindow::Damage:
		return FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);
	case EFortMantisNotifyWindow::RootMotionWarp:
		return FLinearColor(0.07f, 0.3f, 0.86f, 1.0f);
	default:
		return Super::GetEditorColor();
	}
}

UFortAnimNotify_Mantis::UFortAnimNotify_Mantis()
{
	MantisNotifyEvent = EFortMantisNotifyEvent::Invalid;
	MantisBranchRule = EFortMantisBranchRule::Any;
	MantisBranchPath = EFortMantisBranchPath::Default;
}

FString UFortAnimNotify_Mantis::GetNotifyName_Implementation() const
{
	if (MantisNotifyEvent == EFortMantisNotifyEvent::Branch)
	{
		const FText BranchRuleText = StaticEnum<EFortMantisBranchRule>()->GetDisplayNameTextByValue((int64)MantisBranchRule);
		const FText BranchPathText = StaticEnum<EFortMantisBranchPath>()->GetDisplayNameTextByValue((int64)MantisBranchPath);
		if (MantisBranchRule != EFortMantisBranchRule::Off && MantisBranchPath != EFortMantisBranchPath::Default)
		{
			return FString::Printf(TEXT("Mantis(Branch:%s:%s)"), *BranchRuleText.ToString(), *BranchPathText.ToString());
		}

		return FString::Printf(TEXT("Mantis(Branch:%s)"), *BranchRuleText.ToString());
	}

	return FString::Printf(TEXT("Mantis(%s)"), *StaticEnum<EFortMantisNotifyEvent>()->GetDisplayNameTextByValue((int64)MantisNotifyEvent).ToString());
}

void UFortAnimNotify_Mantis::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MantisNotifyEvent == EFortMantisNotifyEvent::Invalid)
	{
		UE_LOG(LogMantis, Error, TEXT("UFortAnimNotify_Mantis on [%s] has an invalid MantisNotifyEvent."), *GetNameSafe(Animation));
		return;
	}

	if (!MeshComp)
	{
		return;
	}

	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		if (UFortMantisPawnComponent* MantisPawnComponent = UFortMantisPawnComponent::FindMantisPawnComponent(FortPawn))
		{
			MantisPawnComponent->HandleNotifyEvent(this, Animation);
		}
	}
}

FLinearColor UFortAnimNotify_Mantis::GetEditorColor()
{
	switch (MantisNotifyEvent)
	{
	case EFortMantisNotifyEvent::Invalid:
		return FLinearColor::Gray;
	case EFortMantisNotifyEvent::Branch:
		return FLinearColor(1.0f, 0.4f, 0.0f, 1.0f);
	case EFortMantisNotifyEvent::EndTechnique:
		return FLinearColor(0.0f, 0.4f, 1.0f, 1.0f);
	default:
		return Super::GetEditorColor();
	}
}
