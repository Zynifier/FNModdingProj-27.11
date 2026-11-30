// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceProvider.h"
#include "DaySequence.h"
#include "DaySequenceActor.h"
#include "DaySequenceSubsystem.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"

ADaySequenceProvider::ADaySequenceProvider(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(USceneComponent::GetDefaultSceneRootVariableName(), true);
	SetRootComponent(SceneRoot);
}

#if WITH_EDITOR
void ADaySequenceProvider::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	if (PropertyName == GET_MEMBER_NAME_CHECKED(ADaySequenceProvider, DaySequenceAssets))
	{
		if (UDaySequenceSubsystem* Subsystem = GetWorld()->GetSubsystem<UDaySequenceSubsystem>())
		{
			if (ADaySequenceActor* DaySequenceActor = Subsystem->GetDaySequenceActor())
			{
				DaySequenceActor->UpdateRootSequence();
			}
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

TArrayView<const TObjectPtr<UDaySequence>> ADaySequenceProvider::GetDaySequenceAssets() const
{
	return DaySequenceAssets;
}
