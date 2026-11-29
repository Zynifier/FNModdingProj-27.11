// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequencePlayer.h"
#include "DaySequenceActor.h"

UDaySequencePlayer::UDaySequencePlayer(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bIgnorePlaybackReplication(false)
{
}

void UDaySequencePlayer::Initialize(UMovieSceneSequence* InSequence, ADaySequenceActor* InDaySequenceActor, const FMovieSceneSequencePlaybackSettings& InSettings)
{
	DaySequenceActor = InDaySequenceActor;
	UMovieSceneSequencePlayer::Initialize(InSequence, InSettings);
}

void UDaySequencePlayer::SetIgnorePlaybackReplication(bool bInIgnorePlaybackReplication)
{
	bIgnorePlaybackReplication = bInIgnorePlaybackReplication;
}

void UDaySequencePlayer::RewindForReplay()
{
	Stop();

	NetSyncProps.LastKnownPosition = FFrameTime(0);
	NetSyncProps.LastKnownStatus = EMovieScenePlayerStatus::Stopped;
	NetSyncProps.LastKnownNumLoops = 0;
}
