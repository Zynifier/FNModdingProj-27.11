// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceModule.h"
#include "DaySequenceActor.h"
#include "DaySequenceActorSpawner.h"
#include "MovieSceneTracksComponentTypes.h"

static void SetStaticTimeOfDayAccessor(ADaySequenceActor* Actor, float InHours)
{
	if (InHours == -MAX_flt)
	{
		Actor->RemoveStaticTimeOfDay(false);
	}
	else
	{
		Actor->SetStaticTimeOfDay(InHours);
	}
}

void FDaySequenceModuleBase::StartupModule()
{
	OnCreateMovieSceneObjectSpawnerHandle = RegisterObjectSpawner(FOnCreateMovieSceneObjectSpawner::CreateStatic(&FDaySequenceActorSpawner::CreateObjectSpawner));

	UE::MovieScene::FMovieSceneTracksComponentTypes::Get()->Accessors.Float.Add(
		ADaySequenceActor::StaticClass(),
		"StaticTimeOfDay",
		&ADaySequenceActor::GetStaticTimeOfDay,
		&SetStaticTimeOfDayAccessor);
}

void FDaySequenceModuleBase::ShutdownModule()
{
	UnregisterObjectSpawner(OnCreateMovieSceneObjectSpawnerHandle);
}

FDelegateHandle FDaySequenceModuleBase::RegisterObjectSpawner(FOnCreateMovieSceneObjectSpawner InOnCreateMovieSceneObjectSpawner)
{
	OnCreateMovieSceneObjectSpawnerDelegates.Add(InOnCreateMovieSceneObjectSpawner);
	return OnCreateMovieSceneObjectSpawnerDelegates.Last().GetHandle();
}

void FDaySequenceModuleBase::UnregisterObjectSpawner(FDelegateHandle InHandle)
{
	OnCreateMovieSceneObjectSpawnerDelegates.RemoveAll([=](const FOnCreateMovieSceneObjectSpawner& Delegate)
	{
		return Delegate.GetHandle() == InHandle;
	});
}

void FDaySequenceModuleBase::GenerateObjectSpawners(TArray<TSharedRef<IMovieSceneObjectSpawner>>& OutSpawners) const
{
	for (const FOnCreateMovieSceneObjectSpawner& Delegate : OnCreateMovieSceneObjectSpawnerDelegates)
	{
		OutSpawners.Add(Delegate.Execute());
	}
}
