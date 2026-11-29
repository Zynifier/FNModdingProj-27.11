// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayFeedbackLine.h"
#include "Components/SkeletalMeshComponent.h"
#include "FortKismetLibrary.h"
#include "Pawns/FortPawn.h"

UFortAnimNotify_PlayFeedbackLine::UFortAnimNotify_PlayFeedbackLine()
{
	bAllowReplication = false;
}

void UFortAnimNotify_PlayFeedbackLine::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn)
	{
		return;
	}

	if (AFortFeedbackManager* FeedbackManager = AFortFeedbackManager::GetFeedbackManager(FortPawn))
	{
		UFortKismetLibrary::TriggerFeedbackEvent(FeedbackManager, Event, FortPawn, nullptr, -1.0f, true, bAllowReplication);
	}
}
