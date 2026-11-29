// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_SpawnEmoteEmitter.h"
#include "Components/SkeletalMeshComponent.h"
#include "FortVehicleInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Pawns/FortPlayerPawn.h"

UFortAnimNotifyState_SpawnEmoteEmitter::UFortAnimNotifyState_SpawnEmoteEmitter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Scale = FVector(1.0f);
}

void UFortAnimNotifyState_SpawnEmoteEmitter::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (FortPawn && FortPawn->GetNetMode() != NM_DedicatedServer)
	{
		if (FortPawn->EmoteParticleSystemComps.Contains(EmitterId))
		{
			if (UParticleSystemComponent* ExistingComponent = FortPawn->EmoteParticleSystemComps[EmitterId])
			{
				ExistingComponent->Deactivate();
			}

			FortPawn->EmoteParticleSystemComps.Remove(EmitterId);
		}
	}
	else
	{
#if WITH_EDITORONLY_DATA
		if (!GIsEditor)
		{
			return;
		}

		if (PreviewEmoteParticleSystemComps.Contains(EmitterId))
		{
			if (UParticleSystemComponent* ExistingComponent = PreviewEmoteParticleSystemComps[EmitterId])
			{
				ExistingComponent->Deactivate();
			}

			PreviewEmoteParticleSystemComps.Remove(EmitterId);
		}
#else
		return;
#endif
	}

	if (!EmitterTemplate)
	{
		return;
	}

	float ScaleMultiplier = 1.0f;
	if (AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(FortPawn))
	{
		if (IFortVehicleInterface* VehicleInterface = PlayerPawn->GetVehicleUInterface().GetInterface())
		{
			ScaleMultiplier = VehicleInterface->GetSpawnPropOnEmoteScalar();
			if (ScaleMultiplier <= 0.0f)
			{
				return;
			}
		}
	}

	if (UParticleSystemComponent* ParticleSystemComponent = UGameplayStatics::SpawnEmitterAttached(EmitterTemplate, MeshComp, SocketName, LocationOffset, RotationOffset, Scale * ScaleMultiplier, EAttachLocation::KeepRelativeOffset, true, EPSCPoolMethod::None, true))
	{
		if (FortPawn)
		{
			FortPawn->EmoteParticleSystemComps.Add(EmitterId, ParticleSystemComponent);
		}
#if WITH_EDITORONLY_DATA
		else
		{
			PreviewEmoteParticleSystemComps.Add(EmitterId, ParticleSystemComponent);
		}
#endif
	}
}

void UFortAnimNotifyState_SpawnEmoteEmitter::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp || !MeshComp->GetOwner())
	{
		return;
	}

	if (AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner()))
	{
		if (FortPawn->EmoteParticleSystemComps.Contains(EmitterId))
		{
			if (UParticleSystemComponent* ExistingComponent = FortPawn->EmoteParticleSystemComps[EmitterId])
			{
				ExistingComponent->Deactivate();
			}

			FortPawn->EmoteParticleSystemComps.Remove(EmitterId);
		}
	}
#if WITH_EDITORONLY_DATA
	else if (PreviewEmoteParticleSystemComps.Contains(EmitterId))
	{
		if (UParticleSystemComponent* ExistingComponent = PreviewEmoteParticleSystemComps[EmitterId])
		{
			ExistingComponent->Deactivate();
		}

		PreviewEmoteParticleSystemComps.Remove(EmitterId);
	}
#endif
}
