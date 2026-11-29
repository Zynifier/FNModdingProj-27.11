// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotifyState_ToySpawn.h"
#include "Abilities/FortAbilitySystemComponent.h"
#include "Abilities/FortGameplayAbility.h"
#include "Animation/AnimMontage.h"
#include "Athena/FortToyAbilityInterface.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/Actor.h"
#include "GameplayAbilitySpec.h"
#include "Pawns/FortPawn.h"

static UGameplayAbility* FindToyAbility(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, UFortAbilitySystemComponent*& OutAbilitySystemComponent)
{
	OutAbilitySystemComponent = nullptr;

	if (!MeshComp || !MeshComp->GetOwner())
	{
		return nullptr;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn)
	{
		return nullptr;
	}

	UFortAbilitySystemComponent* AbilitySystemComponent = Cast<UFortAbilitySystemComponent>(FortPawn->GetAbilitySystemComponent());
	if (!AbilitySystemComponent)
	{
		return nullptr;
	}

	UAnimMontage* Montage = Cast<UAnimMontage>(Animation);

	for (const FGameplayAbilitySpec& AbilitySpec : AbilitySystemComponent->GetActivatableAbilities())
	{
		for (UGameplayAbility* AbilityInstance : AbilitySpec.GetAbilityInstances())
		{
			UFortGameplayAbility* FortAbility = Cast<UFortGameplayAbility>(AbilityInstance);
			if (FortAbility && FortAbility->GetCurrentMontage() == Montage)
			{
				OutAbilitySystemComponent = AbilitySystemComponent;
				return FortAbility;
			}
		}
	}

	return nullptr;
}

void UFortAnimNotifyState_ToySpawn::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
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

	if (FortPawn->GetNetMode() != NM_Client)
	{
		if (FortPawn->EmotePropActors.Contains(PropId))
		{
			FortPawn->EmotePropActors.FindChecked(PropId)->Destroy();
			FortPawn->EmotePropActors.Remove(PropId);
		}

		UFortAbilitySystemComponent* AbilitySystemComponent = nullptr;
		UGameplayAbility* ToyAbility = FindToyAbility(MeshComp, Animation, AbilitySystemComponent);
		if (ToyAbility && ToyAbility->GetClass()->ImplementsInterface(UFortToyAbilityInterface::StaticClass()))
		{
			FTransform SpawnTransform;
			if (bRepositionOnSpawn)
			{
				SpawnTransform = FTransform(RotationOffset, LocationOffset) * ComponentSpaceSpawnPoint * MeshComp->GetComponentTransform();
			}
			else
			{
				SpawnTransform = FTransform(RotationOffset, LocationOffset) * MeshComp->GetSocketTransform(SocketName);
			}

			SpawnTransform.SetScale3D(FVector::OneVector);

			if (AActor* ToyActor = IFortToyAbilityInterface::Execute_NotifyAbilityToSpawnToy(ToyAbility, SpawnTransform))
			{
				ToyActor->AttachToComponent(MeshComp, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
				ToyActor->GetRootComponent()->SetRelativeLocation(LocationOffset);
				ToyActor->GetRootComponent()->SetRelativeRotation(RotationOffset.Quaternion());

				FortPawn->EmotePropActors.Add(PropId, ToyActor);
			}
		}
	}
	else if (FortPawn->GetLocalRole() == ROLE_AutonomousProxy)
	{
		FortPawn->bAutonomousToySpawnPending = true;
	}
}

void UFortAnimNotifyState_ToySpawn::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (!MeshComp)
	{
		return;
	}

	AFortPawn* FortPawn = Cast<AFortPawn>(MeshComp->GetOwner());
	if (!FortPawn || FortPawn->GetNetMode() == NM_Client)
	{
		return;
	}

	AActor* ToyActor = nullptr;
	if (FortPawn->EmotePropActors.Contains(PropId))
	{
		ToyActor = FortPawn->EmotePropActors.FindChecked(PropId);
		FortPawn->EmotePropActors.Remove(PropId);
	}

	UFortAbilitySystemComponent* AbilitySystemComponent = nullptr;
	if (UGameplayAbility* ToyAbility = FindToyAbility(MeshComp, Animation, AbilitySystemComponent))
	{
		if (ToyActor)
		{
			FortPawn->EmotePropActors.Remove(PropId);
			ToyActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);

			if (bRepositionOnLaunch)
			{
				ToyActor->SetActorTransform(FTransform(RotationOffset, LocationOffset) * ComponentSpaceLaunchPoint * MeshComp->GetComponentTransform());
			}
		}

		if (ToyAbility->GetClass()->ImplementsInterface(UFortToyAbilityInterface::StaticClass()))
		{
			IFortToyAbilityInterface::Execute_NotifyAbilityToReleaseToy(ToyAbility);
		}
	}
	else if (ToyActor)
	{
		ToyActor->Destroy();
	}
}
