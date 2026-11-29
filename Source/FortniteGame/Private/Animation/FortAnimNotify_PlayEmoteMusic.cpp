// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_PlayEmoteMusic.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Pawns/FortPawn.h"

void UFortAnimNotify_PlayEmoteMusic::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn)
	{
		return;
	}

	USoundBase* SoundToPlay = Sound;
	APawn* Pawn = Cast<APawn>(MeshComp->GetOwner());
	if (Pawn && !Pawn->IsLocallyControlled())
	{
		SoundToPlay = Sound3P;
	}

	if (UAudioComponent* ExistingAudioComponent = FortPawn->GetEmoteAudioComponent(NAME_None))
	{
		ExistingAudioComponent->FadeOut(0.5f, 0.0f);
	}

	UAudioComponent* AudioComponent = UGameplayStatics::SpawnSoundAttached(SoundToPlay, MeshComp, AttachName, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false, VolumeMultiplier, PitchMultiplier, 0.0f, nullptr, nullptr, true);
	if (AudioComponent)
	{
		FortPawn->AddEmoteAudioComponent(NAME_None, AudioComponent, 0.5f, false);
	}
}
