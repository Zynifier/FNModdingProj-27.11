// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MovieSceneSequencePlayer.h"
#include "DaySequencePlayer.generated.h"

class ADaySequenceActor;

UCLASS(BlueprintType)
class DAYSEQUENCE_API UDaySequencePlayer : public UMovieSceneSequencePlayer
{
	GENERATED_BODY()

public:
	UDaySequencePlayer(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	void Initialize(UMovieSceneSequence* InSequence, ADaySequenceActor* InDaySequenceActor, const FMovieSceneSequencePlaybackSettings& InSettings);

	void SetIgnorePlaybackReplication(bool bInIgnorePlaybackReplication);

	void RewindForReplay();

protected:
	TWeakObjectPtr<ADaySequenceActor> DaySequenceActor;

	bool bIgnorePlaybackReplication;

};
