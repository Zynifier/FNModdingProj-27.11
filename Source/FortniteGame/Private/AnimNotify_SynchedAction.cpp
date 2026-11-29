// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_SynchedAction.h"
#include "Components/SkeletalMeshComponent.h"
#include "Pawns/FortPawn.h"

UAnimNotify_SynchedAction::UAnimNotify_SynchedAction()
{
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(90, 150, 255, 255);
#endif
	bStartFallingPhysic = false;
}

FString UAnimNotify_SynchedAction::GetNotifyName_Implementation() const
{
	return TEXT("Synched Action Notify End");
}

void UAnimNotify_SynchedAction::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		FortPawn->OnSynchedActionNotifyEnd(bStartFallingPhysic);
	}
}
