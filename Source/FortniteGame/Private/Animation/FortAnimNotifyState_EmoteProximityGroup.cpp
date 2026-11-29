// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_EmoteProximityGroup.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "FortKismetLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Pawns/FortPlayerPawn.h"
#include "Player/FortPlayerController.h"
#include "Sound/SoundBase.h"
#include "UI/FrontEnd/FortPlayerControllerFrontEnd.h"

void UFortAnimNotifyState_EmoteProximityGroup::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !Animation)
	{
		UE_LOG(LogScript, VeryVerbose, TEXT("%s: Either MeshComp or Animation is nullptr! MeshComp: %s, Animation: %s"), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(MeshComp), *GetNameSafe(Animation));
		return;
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (!PlayerPawn)
	{
		return;
	}

	AFortPlayerController* LocalPlayerController = UFortKismetLibrary::GetFirstLocalFortPlayerController(PlayerPawn->GetWorld(), true);
	if (!LocalPlayerController)
	{
		return;
	}

	bool bInRange = false;
	AFortPlayerControllerFrontEnd* FrontEndPlayerController = Cast<AFortPlayerControllerFrontEnd>(LocalPlayerController);
	if (UGameplayStatics::AreAnyListenersWithinRange(PlayerPawn, PlayerPawn->GetActorLocation(), GroupMaxRange) || FrontEndPlayerController)
	{
		bInRange = true;
	}

	UpdateGroupMembership(PlayerPawn, LocalPlayerController, bInRange);
}

void UFortAnimNotifyState_EmoteProximityGroup::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (!PlayerPawn)
	{
		return;
	}

	if (AFortPlayerController* LocalPlayerController = UFortKismetLibrary::GetFirstLocalFortPlayerController(PlayerPawn->GetWorld(), true))
	{
		UpdateGroupMembership(PlayerPawn, LocalPlayerController, false);
	}
}

void UFortAnimNotifyState_EmoteProximityGroup::UpdateGroupMembership(AFortPlayerPawn* PlayerPawn, AFortPlayerController* LocalPlayerController, bool bInRange) const
{
	if (!PlayerPawn || !LocalPlayerController)
	{
		return;
	}

	if (!bInRange)
	{
		if (LocalPlayerController->RemoveFromEmoteProximityGroup(PlayerPawn, GroupName))
		{
			UGameplayStatics::PlaySoundAtLocation(PlayerPawn->GetWorld(), SoundOnExitGroup, PlayerPawn->GetActorLocation(), FRotator::ZeroRotator);
		}
		return;
	}

	if (LocalPlayerController->GetEmoteProximityGroupSize(GroupName) >= GroupMaxSize)
	{
		if (!PlayerPawn->IsLocallyControlled() || LocalPlayerController->IsInEmoteProximityGroup(GroupName))
		{
			return;
		}

		LocalPlayerController->ClearEmoteProximityGroup(GroupName);
	}

	if (LocalPlayerController->AddToEmoteProximityGroup(PlayerPawn, GroupName))
	{
		UGameplayStatics::PlaySoundAtLocation(PlayerPawn->GetWorld(), SoundOnEnterGroup, PlayerPawn->GetActorLocation(), FRotator::ZeroRotator);
	}
}
