// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequence.h"
#include "DaySequenceActor.h"
#include "HAL/IConsoleManager.h"
#include "MovieScene.h"
#include "Misc/FrameRate.h"

DEFINE_LOG_CATEGORY(LogDaySequence);

static TAutoConsoleVariable<int32> CVarDefaultLockEngineToDisplayRate(
	TEXT("DaySequence.DefaultLockEngineToDisplayRate"),
	0,
	TEXT("0: Playback locked to playback frames\n1: Unlocked playback with sub frame interpolation"),
	ECVF_Default);

static TAutoConsoleVariable<FString> CVarDefaultTickResolution(
	TEXT("DaySequence.DefaultTickResolution"),
	TEXT("24000fps"),
	TEXT("Specifies the default tick resolution for newly created Day sequences. Examples: 30 fps, 120/1 (120 fps), 30000/1001 (29.97), 0.01s (10ms)."),
	ECVF_Default);

static TAutoConsoleVariable<FString> CVarDefaultDisplayRate(
	TEXT("DaySequence.DefaultDisplayRate"),
	TEXT("30fps"),
	TEXT("Specifies the default display frame rate for newly created Day sequences; also defines frame locked frame rate where sequences are set to be frame locked. Examples: 30 fps, 120/1 (120 fps), 30000/1001 (29.97), 0.01s (10ms)."),
	ECVF_Default);

static TAutoConsoleVariable<int32> CVarDefaultClockSource(
	TEXT("DaySequence.DefaultClockSource"),
	0,
	TEXT("Specifies the default clock source for newly created Day sequences. 0: Tick, 1: Platform, 2: Audio, 3: RelativeTimecode, 4: Timecode, 5: Custom"),
	ECVF_Default);

UDaySequence::UDaySequence(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UDaySequence::Initialize(EObjectFlags Flags)
{
	MovieScene = NewObject<UMovieScene>(this, NAME_None, Flags);

	if (!(Flags & RF_Transactional))
	{
		MovieScene->ClearFlags(RF_Transactional);
	}

	const int32 LockEngineToDisplayRate = CVarDefaultLockEngineToDisplayRate.GetValueOnGameThread();
	MovieScene->SetEvaluationType(LockEngineToDisplayRate == 0 ? EMovieSceneEvaluationType::FrameLocked : EMovieSceneEvaluationType::WithSubFrames);

	FFrameRate TickResolution(60000, 1);
	TryParseString(TickResolution, *CVarDefaultTickResolution.GetValueOnGameThread());
	MovieScene->SetTickResolutionDirectly(TickResolution);

	FFrameRate DisplayRate(30, 1);
	TryParseString(DisplayRate, *CVarDefaultDisplayRate.GetValueOnGameThread());
	MovieScene->SetDisplayRate(DisplayRate);

	const EUpdateClockSource ClockSource = static_cast<EUpdateClockSource>(CVarDefaultClockSource.GetValueOnGameThread());
	MovieScene->SetClockSource(ClockSource);
}
