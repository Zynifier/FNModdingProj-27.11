// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceTrack.h"
#include "Sections/MovieSceneSubSection.h"

#define LOCTEXT_NAMESPACE "DaySequenceTrack"

UDaySequenceTrack::UDaySequenceTrack(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SupportedBlendTypes.Add(EMovieSceneBlendType::Absolute);
#if WITH_EDITORONLY_DATA
	SetDisplayName(LOCTEXT("TrackName", "Subsequences"));
#endif
}

UMovieSceneSection* UDaySequenceTrack::CreateNewSection()
{
	return NewObject<UMovieSceneSubSection>(this, NAME_None, GetFlags());
}

#if WITH_EDITORONLY_DATA
FText UDaySequenceTrack::GetDisplayName() const
{
	return UMovieSceneNameableTrack::GetDisplayName();
}
#endif

#undef LOCTEXT_NAMESPACE
