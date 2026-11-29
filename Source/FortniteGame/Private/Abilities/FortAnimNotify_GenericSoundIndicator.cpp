// Copyright Epic Games, Inc. All Rights Reserved.

#include "Abilities/FortAnimNotify_GenericSoundIndicator.h"
#include "Components/FortSoundIndicatorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "FortKismetLibrary.h"
#include "Pawns/FortPawn.h"
#include "Player/FortPlayerController.h"
#include "Sound/SoundBase.h"

UFortAnimNotify_GenericSoundIndicator::UFortAnimNotify_GenericSoundIndicator(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bTryUsingOwnerSoundIndicator = false;
	MaxAudibleDistance = 0.0f;
	IndicatorType = (EFortSoundIndicatorTypes)0;
	bIgnoreForLocalPlayer = true;
	ShowAffiliations = { EFortTeamAffiliation::Friendly, EFortTeamAffiliation::Neutral, EFortTeamAffiliation::Hostile };
}

FString UFortAnimNotify_GenericSoundIndicator::GetNotifyName_Implementation() const
{
	return TEXT("NotifyGenericSoundIndicator");
}

void UFortAnimNotify_GenericSoundIndicator::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (!MeshComp)
	{
		return;
	}

	AActor* Owner = MeshComp->GetOwner();
	AFortPawn* FortPawn = Cast<AFortPawn>(Owner);
	UFortSoundIndicatorComponent* SoundIndicatorComponent = Owner ? Owner->FindComponentByClass<UFortSoundIndicatorComponent>() : nullptr;

	if (bTryUsingOwnerSoundIndicator && SoundIndicatorComponent)
	{
		SoundIndicatorComponent->ShowSoundIndicator(MeshComp->GetComponentLocation(), BaseSound.Get());
		return;
	}

	const float AudibleDistance = BaseSound.Get() ? BaseSound.Get()->GetMaxDistance() : MaxAudibleDistance;

	TArray<AFortPlayerController*> IgnoreOnControllers;
	if (bIgnoreForLocalPlayer && FortPawn)
	{
		if (AFortPlayerController* FortPlayerController = Cast<AFortPlayerController>(FortPawn->Controller))
		{
			IgnoreOnControllers.Add(FortPlayerController);
		}
	}

	UFortKismetLibrary::ShowSoundIndicatorLocal(Owner, Owner, MeshComp->GetComponentLocation(), AudibleDistance, IndicatorType, IgnoreOnControllers, Owner, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), nullptr, nullptr);
}
