// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceDirector.h"
#include "DaySequencePlayer.h"
#include "EntitySystem/MovieSceneSequenceInstance.h"
#include "Evaluation/MovieSceneEvaluationTemplateInstance.h"
#include "GameFramework/Actor.h"
#include "IMovieScenePlayer.h"
#include "Misc/FrameRate.h"
#include "MovieScene.h"
#include "MovieSceneSequence.h"
#include "MovieSceneSequenceID.h"
#include "UObject/Stack.h"

static UObject* DaySequenceDirectorItemToObject(UObject* Item)
{
	return Item;
}

static UObject* DaySequenceDirectorItemToObject(const TWeakObjectPtr<UObject>& Item)
{
	return Item.Get();
}

static FQualifiedFrameTime DaySequenceDirectorGetTime(IMovieScenePlayer* PlayerInterface, FMovieSceneSequenceID SequenceID)
{
	FMovieSceneRootEvaluationTemplateInstance& EvaluationTemplate = PlayerInterface->GetEvaluationTemplate();
	UMovieSceneSequence* Sequence = EvaluationTemplate.GetSequence(SequenceID);
	const UE::MovieScene::FSequenceInstance* Instance = EvaluationTemplate.FindInstance(SequenceID);

	if (Sequence && Instance)
	{
		const FFrameRate DisplayRate = Sequence->GetMovieScene()->GetDisplayRate();
		const FMovieSceneContext& Context = Instance->GetContext();
		const FFrameTime Time = FFrameRate::TransformTime(Context.GetTime(), Context.GetFrameRate(), DisplayRate);
		return FQualifiedFrameTime(Time, DisplayRate);
	}

	return FQualifiedFrameTime(FFrameTime(0), FFrameRate(60000, 1));
}

AActor* UDaySequenceDirector::GetBoundActor(FMovieSceneObjectBindingID ObjectBinding)
{
	IMovieScenePlayer* PlayerInterface = IMovieScenePlayer::Get(MovieScenePlayerIndex);
	if (!PlayerInterface)
	{
		FFrame::KismetExecutionMessage(TEXT("No player interface available or assigned."), ELogVerbosity::Error);
		return nullptr;
	}

	for (auto&& Item : ObjectBinding.ResolveBoundObjects(FMovieSceneSequenceID(SubSequenceID), *PlayerInterface))
	{
		if (AActor* Actor = Cast<AActor>(DaySequenceDirectorItemToObject(Item)))
		{
			return Actor;
		}
	}

	return nullptr;
}

TArray<AActor*> UDaySequenceDirector::GetBoundActors(FMovieSceneObjectBindingID ObjectBinding)
{
	TArray<AActor*> Actors;

	IMovieScenePlayer* PlayerInterface = IMovieScenePlayer::Get(MovieScenePlayerIndex);
	if (!PlayerInterface)
	{
		FFrame::KismetExecutionMessage(TEXT("No player interface available or assigned."), ELogVerbosity::Error);
		return Actors;
	}

	for (auto&& Item : ObjectBinding.ResolveBoundObjects(FMovieSceneSequenceID(SubSequenceID), *PlayerInterface))
	{
		if (AActor* Actor = Cast<AActor>(DaySequenceDirectorItemToObject(Item)))
		{
			Actors.Add(Actor);
		}
	}

	return Actors;
}

UObject* UDaySequenceDirector::GetBoundObject(FMovieSceneObjectBindingID ObjectBinding)
{
	IMovieScenePlayer* PlayerInterface = IMovieScenePlayer::Get(MovieScenePlayerIndex);
	if (!PlayerInterface)
	{
		FFrame::KismetExecutionMessage(TEXT("No player interface available or assigned."), ELogVerbosity::Error);
		return nullptr;
	}

	for (auto&& Item : ObjectBinding.ResolveBoundObjects(FMovieSceneSequenceID(SubSequenceID), *PlayerInterface))
	{
		if (UObject* Object = DaySequenceDirectorItemToObject(Item))
		{
			return Object;
		}
	}

	return nullptr;
}

TArray<UObject*> UDaySequenceDirector::GetBoundObjects(FMovieSceneObjectBindingID ObjectBinding)
{
	TArray<UObject*> Objects;

	IMovieScenePlayer* PlayerInterface = IMovieScenePlayer::Get(MovieScenePlayerIndex);
	if (!PlayerInterface)
	{
		FFrame::KismetExecutionMessage(TEXT("No player interface available or assigned."), ELogVerbosity::Error);
		return Objects;
	}

	for (auto&& Item : ObjectBinding.ResolveBoundObjects(FMovieSceneSequenceID(SubSequenceID), *PlayerInterface))
	{
		if (UObject* Object = DaySequenceDirectorItemToObject(Item))
		{
			Objects.Add(Object);
		}
	}

	return Objects;
}

FQualifiedFrameTime UDaySequenceDirector::GetCurrentTime() const
{
	IMovieScenePlayer* PlayerInterface = IMovieScenePlayer::Get(MovieScenePlayerIndex);
	if (PlayerInterface)
	{
		return DaySequenceDirectorGetTime(PlayerInterface, FMovieSceneSequenceID(SubSequenceID));
	}

	return FQualifiedFrameTime(FFrameTime(0), FFrameRate(60000, 1));
}

FQualifiedFrameTime UDaySequenceDirector::GetMasterSequenceTime() const
{
	return GetRootSequenceTime();
}

FQualifiedFrameTime UDaySequenceDirector::GetRootSequenceTime() const
{
	IMovieScenePlayer* PlayerInterface = IMovieScenePlayer::Get(MovieScenePlayerIndex);
	if (PlayerInterface)
	{
		return DaySequenceDirectorGetTime(PlayerInterface, MovieSceneSequenceID::Root);
	}

	return FQualifiedFrameTime(FFrameTime(0), FFrameRate(60000, 1));
}

UMovieSceneSequence* UDaySequenceDirector::GetSequence()
{
	IMovieScenePlayer* PlayerInterface = IMovieScenePlayer::Get(MovieScenePlayerIndex);
	if (!PlayerInterface)
	{
		FFrame::KismetExecutionMessage(TEXT("No sequence player."), ELogVerbosity::Error);
		return nullptr;
	}

	return PlayerInterface->GetEvaluationTemplate().GetSequence(FMovieSceneSequenceID(SubSequenceID));
}
