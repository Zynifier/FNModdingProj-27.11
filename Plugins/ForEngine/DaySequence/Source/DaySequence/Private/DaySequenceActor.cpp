// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceActor.h"
#include "Net/UnrealNetwork.h"
#include "DaySequence.h"
#include "DaySequencePlayer.h"
#include "DaySequenceTrack.h"
#include "Engine/World.h"
#include "Engine/ActorChannel.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "DisplayDebugHelpers.h"
#include "GameFramework/HUD.h"
#include "Engine/Texture2D.h"
#include "Components/BillboardComponent.h"
#include "UObject/ConstructorHelpers.h"
#if WITH_EDITOR
#include "LevelSequenceActor.h"
#include "PropertyHandle.h"
#endif
#include "Misc/FrameRate.h"
#include "Misc/Timecode.h"
#include "MovieScene.h"
#include "MovieSceneSequencePlayer.h"
#include "MovieSceneTimeHelpers.h"
#include "Sections/MovieSceneSubSection.h"
#include "Tracks/MovieSceneSubTrack.h"

TMulticastDelegate<void(ADaySequenceActor*)> ADaySequenceActor::OnPreUpdateRootSequence;
TMulticastDelegate<void(ADaySequenceActor*)> ADaySequenceActor::OnPostUpdateRootSequence;

static float TimecodeToSeconds(const FTimecode& Timecode, const TOptional<FFrameRate>& FrameRate)
{
	if (!FrameRate.IsSet())
	{
		return (float)((float)((float)Timecode.Minutes * 60.0f) + (float)((float)Timecode.Hours * 3600.0f)) + (float)Timecode.Seconds;
	}

	const FFrameNumber Frames = Timecode.ToFrameNumber(FrameRate.GetValue());
	return FrameRate->AsSeconds(FFrameTime(Frames));
}

static int32 GDaySequenceDebugLevel = 0;
static FAutoConsoleVariableRef CVarDaySequenceDebugLevel(
	TEXT("DaySequence.DebugLevel"),
	GDaySequenceDebugLevel,
	TEXT("The debug level to use."));

static int32 GTimeOfDayFrameBudget = 30;
static FAutoConsoleVariableRef CVarTimeOfDayFrameBudget(
	TEXT("TimeOfDay.FrameBudget"),
	GTimeOfDayFrameBudget,
	TEXT("(Default: 30us) Approximate max per-frame budget for time-of-day actors in microseconds."));

static FTimecode HoursToTimecode(float Seconds, const TOptional<FFrameRate>& FrameRate)
{
	if (FrameRate.IsSet())
	{
		const FFrameTime Time = FrameRate->AsFrameTime(Seconds);
		const bool bDropFrame = FTimecode::IsDropFormatTimecodeSupported(FrameRate.GetValue()) && FTimecode::UseDropFormatTimecodeByDefaultWhenSupported();
		return FTimecode::FromFrameNumber(Time.FrameNumber, FrameRate.GetValue(), bDropFrame);
	}

	const float WholeHours = FMath::FloorToFloat(Seconds * 0.00027777778f);
	const float SecondsAfterHours = Seconds - WholeHours * 3600.0f;
	const float WholeMinutes = FMath::FloorToFloat(SecondsAfterHours * 0.016666668f);
	const float RemainingSeconds = SecondsAfterHours - WholeMinutes * 60.0f;
	return FTimecode((int32)WholeHours, (int32)WholeMinutes, (int32)FMath::FloorToFloat(RemainingSeconds), 0, false);
}

ADaySequenceActor::ADaySequenceActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bRunDayCycle(true)
	, bUseInterpCurve(false)
	, DayLength(24, 0, 0, 0, false)
	, TimePerCycle(0, 5, 0, 0, false)
	, InitialTimeOfDay(6, 0, 0, 0, false)
	, bRootSequenceUpdatePending(false)
	, DaySequenceName(TEXT("DaySequence"))
	, LastDebugLevel(0)
{
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(USceneComponent::GetDefaultSceneRootVariableName());
	SetRootComponent(SceneRoot);

#if WITH_EDITORONLY_DATA
	if (!IsRunningCommandlet())
	{
		struct FConstructorStatics
		{
			ConstructorHelpers::FObjectFinderOptional<UTexture2D> SpriteTexture;
			FConstructorStatics()
				: SpriteTexture(TEXT("/Engine/EditorResources/S_LevelSequence"))
			{
			}
		};
		static FConstructorStatics ConstructorStatics;

		UBillboardComponent* SpriteComponent = GetSpriteComponent();
		if (SpriteComponent)
		{
			SpriteComponent->Sprite = ConstructorStatics.SpriteTexture.Get();
			SpriteComponent->SetupAttachment(RootComponent);
			SpriteComponent->SetUsingAbsoluteScale(true);
			SpriteComponent->bReceivesDecals = false;
			SpriteComponent->bIsScreenSizeScaled = true;
		}
	}
#endif

#if WITH_EDITORONLY_DATA
	TimeOfDayPreview = FTimecode(6, 0, 0, 0, false);
#endif

	PrimaryActorTick.bCanEverTick = true;

	SequencePlayer = CreateDefaultSubobject<UDaySequencePlayer>(TEXT("AnimationPlayer"), true);
	BindingOverrides = CreateDefaultSubobject<UMovieSceneBindingOverrides>(TEXT("BindingOverrides"));

	bAlwaysRelevant = true;
	bReplicates = true;
	bReplicatePlayback = false;
	bReplicateUsingRegisteredSubObjectList = false;
	SetCanBeDamaged(false);

	if (!IsTemplate())
	{
		AHUD::OnShowDebugInfo.AddUObject(this, &ADaySequenceActor::OnShowDebugInfo);
	}
}

void ADaySequenceActor::PostInitProperties()
{
	Super::PostInitProperties();

	SequencePlayer->SetPlaybackClient(TScriptInterface<IMovieScenePlaybackClient>(this));
}

void ADaySequenceActor::PostLoad()
{
	Super::PostLoad();

#if WITH_EDITORONLY_DATA
	TimeOfDayPreview = InitialTimeOfDay;
#endif

	InitializeRootSequence();

#if WITH_EDITORONLY_DATA
	UBillboardComponent* SpriteComponent = FindComponentByClass<UBillboardComponent>();
	if (SpriteComponent)
	{
		if (SpriteComponent->GetAttachParent() != RootComponent)
		{
			SpriteComponent->SetupAttachment(RootComponent);
		}
	}
#endif
}

#if WITH_EDITOR
void ADaySequenceActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	if (PropertyName == GET_MEMBER_NAME_CHECKED(ADaySequenceActor, DaySequences))
	{
		UpdateRootSequence();
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(ADaySequenceActor, TimeOfDayPreview))
	{
		SetTimeOfDayPreview(GetTimeOfDayPreview());
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(ADaySequenceActor, DayLength))
	{
		SetDayLengthFromHours(GetDayLength());
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(ADaySequenceActor, TimePerCycle))
	{
		SetTimePerCycleFromHours(GetTimePerCycle());
		UpdateRootSequence();
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(ADaySequenceActor, InitialTimeOfDay))
	{
		const float ClampedHours = FMath::Clamp(GetInitialTimeOfDay(), 0.0f, GetDayLength());

		TOptional<FFrameRate> DisplayRate;
		if (RootSequence)
		{
			DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
		}

		InitialTimeOfDay = HoursToTimecode(ClampedHours * 3600.0f, DisplayRate);
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}

bool ADaySequenceActor::CanChangeIsSpatiallyLoadedFlag() const
{
	return false;
}

bool ADaySequenceActor::GetReferencedContentObjects(TArray<UObject*>& Objects) const
{
	for (const TPair<FName, FDaySequenceAssetData>& Pair : DaySequences)
	{
		if (Pair.Value.Sequence)
		{
			Objects.Add(Pair.Value.Sequence);
		}
	}

	Super::GetReferencedContentObjects(Objects);
	return true;
}

void ADaySequenceActor::SetDayLengthFromHours(float Hours)
{
	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	float OneSecondInSeconds = 1.0f;
	if (DisplayRate.IsSet())
	{
		const int32 FramesPerSecond = FMath::Max(0, FMath::CeilToInt((float)DisplayRate->AsDecimal()));
		OneSecondInSeconds = DisplayRate->AsSeconds(FFrameTime(FramesPerSecond));
	}

	const float ClampedHours = FMath::Max(Hours, OneSecondInSeconds * 0.00027777778f);
	DayLength = HoursToTimecode(ClampedHours * 3600.0f, DisplayRate);
}

void ADaySequenceActor::SetTimePerCycleFromHours(float Hours)
{
	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	float OneSecondInSeconds = 1.0f;
	if (DisplayRate.IsSet())
	{
		const int32 FramesPerSecond = FMath::Max(0, FMath::CeilToInt((float)DisplayRate->AsDecimal()));
		OneSecondInSeconds = DisplayRate->AsSeconds(FFrameTime(FramesPerSecond));
	}

	const float ClampedHours = FMath::Max(Hours, OneSecondInSeconds * 0.00027777778f);
	TimePerCycle = HoursToTimecode(ClampedHours * 3600.0f, DisplayRate);
}
#endif

bool ADaySequenceActor::ReplicateSubobjects(UActorChannel* Channel, FOutBunch* Bunch, FReplicationFlags* RepFlags)
{
	bool bWroteSomething = Super::ReplicateSubobjects(Channel, Bunch, RepFlags);
	bWroteSomething |= Channel->ReplicateSubobject(SequencePlayer, *Bunch, *RepFlags);
	return bWroteSomething;
}

void ADaySequenceActor::RewindForReplay()
{
	if (SequencePlayer)
	{
		SequencePlayer->RewindForReplay();
	}
}

void ADaySequenceActor::BeginPlay()
{
	Super::BeginPlay();

	if (GetFirstDaySequence())
	{
		SequencePlayer->PlayLooping(-1);
		if (!bRunDayCycle)
		{
			SequencePlayer->Pause();
		}
	}
}

void ADaySequenceActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (SequencePlayer)
	{
		SequencePlayer->Stop();
		SequencePlayer->OnPlay.RemoveAll(this);
		SequencePlayer->OnPlayReverse.RemoveAll(this);
		SequencePlayer->OnStop.RemoveAll(this);
		SequencePlayer->TearDown();
	}

	Super::EndPlay(EndPlayReason);
}

void ADaySequenceActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bRootSequenceUpdatePending)
	{
		if (GetWorld())
		{
			if (GetWorld()->WorldType == EWorldType::Editor)
			{
				UpdateRootSequence();
				bRootSequenceUpdatePending = false;
			}
		}
	}

	if (GDaySequenceDebugLevel != LastDebugLevel)
	{
		OnDebugLevelChanged.Broadcast(GDaySequenceDebugLevel);
		LastDebugLevel = GDaySequenceDebugLevel;
	}
}

bool ADaySequenceActor::ShouldTickIfViewportsOnly() const
{
	return GetWorld() != nullptr && GetWorld()->WorldType == EWorldType::Editor;
}

void ADaySequenceActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (GetLocalRole() == ROLE_Authority)
	{
		SetReplicates(bReplicatePlayback);
	}

	SequencePlayer->InitializeForTick(this);
	SequencePlayer->OnSequenceUpdated().AddUObject(this, &ADaySequenceActor::OnSequencePlayerUpdated);

	ReinitializePlayer();
}

void ADaySequenceActor::OnConstruction(const FTransform& Transform)
{
	bRootSequenceUpdatePending = true;
}

void ADaySequenceActor::OnSequencePlayerUpdated(const UMovieSceneSequencePlayer& Player, FFrameTime CurrentTime, FFrameTime PreviousTime)
{
	const float CurrentTimeOfDay = FrameTimeToTimeOfDay(CurrentTime);
	const float PreviousTimeOfDay = FrameTimeToTimeOfDay(PreviousTime);
	SequencePlayerUpdated(CurrentTimeOfDay, PreviousTimeOfDay);
}

float ADaySequenceActor::FrameTimeToTimeOfDay(const FFrameTime& FrameTime) const
{
	const FFrameRate DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();

	const FFrameNumber TimePerCycleFrames = TimePerCycle.ToFrameNumber(DisplayRate);
	const float TimePerCycleSeconds = DisplayRate.AsSeconds(FFrameTime(TimePerCycleFrames));
	const float CycleRatio = DisplayRate.AsSeconds(FrameTime) / TimePerCycleSeconds;

	const FFrameNumber DayLengthFrames = DayLength.ToFrameNumber(DisplayRate);
	const float DayLengthHours = DisplayRate.AsSeconds(FFrameTime(DayLengthFrames)) * 0.00027777778f;

	return DayLengthHours * CycleRatio;
}

void ADaySequenceActor::ReinitializePlayer()
{
	InitializeRootSequence();

	if (GetWorld()->IsGameWorld())
	{
		TSharedPtr<FDaySequenceStaticTimeController> StaticController = StaticTimeOfDay.Pin();

		FMovieSceneSequencePlaybackSettings Settings;
		Settings.bAutoPlay = true;
		Settings.LoopCount.Value = -1;
		Settings.TickInterval.TickIntervalSeconds = PrimaryActorTick.TickInterval;
		Settings.TickInterval.EvaluationBudgetMicroseconds = 0.0f;
		Settings.TickInterval.bTickWhenPaused = PrimaryActorTick.bTickEvenWhenPaused;
		Settings.TickInterval.bAllowRounding = true;
		Settings.PlayRate = 1.0f;
		Settings.bRandomStartTime = false;
		Settings.bDisableMovementInput = false;
		Settings.bDisableLookAtInput = false;
		Settings.bHidePlayer = false;
		Settings.bHideHud = false;
		Settings.bDisableCameraCuts = true;
		Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::None;
		Settings.bPauseAtEnd = false;
		Settings.bInheritTickIntervalFromOwner = false;
		Settings.bDynamicWeighting = false;
		Settings.TickInterval.EvaluationBudgetMicroseconds = (float)GTimeOfDayFrameBudget;

		if (RootSequence && RootSequence->GetMovieScene())
		{
			const float DayRatio = GetInitialTimeOfDay() / GetDayLength();
			const float CycleFraction = DayRatio - FMath::FloorToFloat(DayRatio);

			const FFrameRate DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
			const FFrameNumber TimePerCycleFrames = TimePerCycle.ToFrameNumber(DisplayRate);
			Settings.StartTime = DisplayRate.AsSeconds(FFrameTime(TimePerCycleFrames)) * CycleFraction;
		}

		SequencePlayer->Initialize(RootSequence, this, Settings);

		if (StaticController.IsValid())
		{
			TSharedPtr<FMovieSceneTimeController> CurrentController = SequencePlayer->GetTimeController();
			if (static_cast<FMovieSceneTimeController*>(StaticController.Get()) != CurrentController.Get())
			{
				StaticController->InnerController = CurrentController;
				SequencePlayer->SetTimeController(StaticController);
			}
		}
	}
}

bool ADaySequenceActor::GetIsReplicatedPlayback() const
{
	return bReplicatePlayback;
}

bool ADaySequenceActor::ContainsDaySequence(const UDaySequence* InDaySequence)
{
	if (!InDaySequence)
	{
		return false;
	}

	for (const TPair<FName, FDaySequenceAssetData>& Pair : DaySequences)
	{
		if (Pair.Value.Sequence == InDaySequence)
		{
			return true;
		}
	}

	return false;
}

int32 ADaySequenceActor::GetBias(FName SequenceKey)
{
	int32 Bias = 0;

	if (const TWeakObjectPtr<UDaySequenceTrack>* TrackPtr = SequenceTracks.Find(SequenceKey))
	{
		if (UDaySequenceTrack* Track = TrackPtr->Get())
		{
			const TArray<UMovieSceneSection*> Sections = Track->GetAllSections();
			if (Sections.Num() > 0)
			{
				if (UMovieSceneSubSection* SubSection = Cast<UMovieSceneSubSection>(Sections[0]))
				{
					Bias = SubSection->Parameters.HierarchicalBias;
				}
			}
		}
	}

	return Bias;
}

float ADaySequenceActor::GetDayLength() const
{
	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	return TimecodeToSeconds(DayLength, DisplayRate) * 0.00027777778f;
}

UDaySequence* ADaySequenceActor::GetDaySequence(FName SequenceName) const
{
	if (const FDaySequenceAssetData* AssetData = DaySequences.Find(SequenceName))
	{
		return AssetData->Sequence;
	}

	return nullptr;
}

UDaySequence* ADaySequenceActor::GetFirstDaySequence() const
{
	for (const TPair<FName, FDaySequenceAssetData>& Pair : DaySequences)
	{
		if (Pair.Value.Sequence)
		{
			return Pair.Value.Sequence;
		}
	}

	return nullptr;
}

float ADaySequenceActor::GetInitialTimeOfDay() const
{
	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	return TimecodeToSeconds(InitialTimeOfDay, DisplayRate) * 0.00027777778f;
}

UDaySequencePlayer* ADaySequenceActor::GetSequencePlayer() const
{
	UDaySequencePlayer* Player = nullptr;
	if (SequencePlayer && SequencePlayer->GetSequence())
	{
		Player = SequencePlayer;
	}

	return Player;
}

float ADaySequenceActor::GetStaticTimeOfDay() const
{
	TSharedPtr<FDaySequenceStaticTimeController> StaticController = StaticTimeOfDay.Pin();
	if (StaticController.IsValid())
	{
		return StaticController->StaticTimeOfDay;
	}

	return -FLT_MAX;
}

float ADaySequenceActor::GetTimeOfDay() const
{
	UWorld* World = GetWorld();
	if (!RootSequence || !GetFirstDaySequence() || !SequencePlayer || !World || !World->IsGameWorld())
	{
		return GetInitialTimeOfDay();
	}

	const FFrameRate DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	const FQualifiedFrameTime CurrentTime = SequencePlayer->GetCurrentTime();

	const FFrameNumber TimePerCycleFrames = TimePerCycle.ToFrameNumber(DisplayRate);
	const float TimePerCycleSeconds = DisplayRate.AsSeconds(FFrameTime(TimePerCycleFrames));
	const float CycleRatio = CurrentTime.AsSeconds() / TimePerCycleSeconds;

	const FFrameNumber DayLengthFrames = DayLength.ToFrameNumber(DisplayRate);
	const float DayLengthHours = DisplayRate.AsSeconds(FFrameTime(DayLengthFrames)) * 0.00027777778f;

	return DayLengthHours * CycleRatio;
}

#if WITH_EDITOR
float ADaySequenceActor::GetTimeOfDayPreview() const
{
	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	return TimecodeToSeconds(TimeOfDayPreview, DisplayRate) * 0.00027777778f;
}
#endif

float ADaySequenceActor::GetTimePerCycle() const
{
	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	return TimecodeToSeconds(TimePerCycle, DisplayRate) * 0.00027777778f;
}

bool ADaySequenceActor::IsMuteSequence(FName SequenceKey)
{
	bool bMuted = false;

	if (const TWeakObjectPtr<UDaySequenceTrack>* TrackPtr = SequenceTracks.Find(SequenceKey))
	{
		if (TrackPtr->IsValid())
		{
			if (UDaySequenceTrack* Track = TrackPtr->Get())
			{
				bMuted = Track->IsEvalDisabled();
			}
		}
	}

	return bMuted;
}

bool ADaySequenceActor::IsPaused() const
{
	return SequencePlayer ? SequencePlayer->IsPaused() : false;
}

bool ADaySequenceActor::IsPlaying() const
{
	return SequencePlayer ? SequencePlayer->IsPlaying() : false;
}

void ADaySequenceActor::Multicast_SetTimePerCycle_Implementation(float InHours)
{
	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	const bool bIsGameWorld = GetWorld()->IsGameWorld();
	float CurrentTimeOfDay = 0.0f;
	if (bIsGameWorld)
	{
		CurrentTimeOfDay = GetTimeOfDay();
	}

	float OneSecondInSeconds = 1.0f;
	if (DisplayRate.IsSet())
	{
		const int32 FramesPerSecond = FMath::Max(0, FMath::CeilToInt((float)DisplayRate->AsDecimal()));
		OneSecondInSeconds = DisplayRate->AsSeconds(FFrameTime(FramesPerSecond));
	}

	const float ClampedHours = FMath::Max(InHours, OneSecondInSeconds * 0.00027777778f);
	const float TotalSeconds = ClampedHours * 3600.0f;

	FTimecode NewTimePerCycle;
	if (DisplayRate.IsSet())
	{
		const FFrameTime NewTime = DisplayRate->AsFrameTime(TotalSeconds);
		const bool bDropFrame = FTimecode::IsDropFormatTimecodeSupported(DisplayRate.GetValue()) && FTimecode::UseDropFormatTimecodeByDefaultWhenSupported();
		NewTimePerCycle = FTimecode::FromFrameNumber(NewTime.FrameNumber, DisplayRate.GetValue(), bDropFrame);
	}
	else
	{
		const float WholeHours = FMath::FloorToFloat(ClampedHours);
		const float SecondsAfterHours = TotalSeconds - WholeHours * 3600.0f;
		const float WholeMinutes = FMath::FloorToFloat(SecondsAfterHours * 0.016666668f);
		const float RemainingSeconds = SecondsAfterHours + WholeMinutes * -60.0f;
		NewTimePerCycle = FTimecode((int32)WholeHours, (int32)WholeMinutes, (int32)FMath::FloorToFloat(RemainingSeconds), 0, false);
	}

	if (NewTimePerCycle.Hours != TimePerCycle.Hours
		|| NewTimePerCycle.Minutes != TimePerCycle.Minutes
		|| NewTimePerCycle.Seconds != TimePerCycle.Seconds
		|| NewTimePerCycle.Frames != TimePerCycle.Frames)
	{
		UMovieScene* MovieScene = RootSequence->GetMovieScene();
		const FFrameRate RootDisplayRate = MovieScene->GetDisplayRate();
		const FFrameRate RootTickResolution = MovieScene->GetTickResolution();

		const int32 NumSeconds = (int32)((float)((float)NewTimePerCycle.Minutes * 60.0f) + (float)((float)NewTimePerCycle.Hours * 3600.0f) + (float)NewTimePerCycle.Seconds) + 1;
		const int32 DisplayFramesPerSecond = RootDisplayRate.Numerator / RootDisplayRate.Denominator;
		const int32 TickFramesPerSecond = RootTickResolution.Numerator / RootTickResolution.Denominator;

		if (NumSeconds * RootDisplayRate.Numerator / RootDisplayRate.Denominator * TickFramesPerSecond / (DisplayFramesPerSecond * TickFramesPerSecond) == NumSeconds)
		{
			TimePerCycle = NewTimePerCycle;

			if (bIsGameWorld)
			{
				const FFrameRate TimecodeRate(60000, 1);
				const FFrameNumber TimePerCycleFrames = TimePerCycle.ToFrameNumber(TimecodeRate);
				const float TimePerCycleSeconds = TimecodeRate.AsSeconds(FFrameTime(TimePerCycleFrames));
				const int32 PlaybackDuration = RootTickResolution.AsFrameTime(TimePerCycleSeconds).FrameNumber.Value;

				MovieScene->MarkAsChanged();
				MovieScene->SetPlaybackRange(FFrameNumber(0), PlaybackDuration, true);

				for (UMovieSceneSection* Section : MovieScene->GetAllSections())
				{
					if (Section && Section->IsA<UMovieSceneSubSection>())
					{
						FitSubSectionToRootSequence(Cast<UMovieSceneSubSection>(Section));
					}
				}

				const TRange<FFrameNumber> PlaybackRange = MovieScene->GetPlaybackRange();
				const FFrameNumber LowerFrame = UE::MovieScene::DiscreteInclusiveLower(PlaybackRange);
				const FFrameNumber UpperFrame = UE::MovieScene::DiscreteExclusiveUpper(PlaybackRange);
				const FFrameNumber DisplayUpper = FFrameRate::TransformTime(FFrameTime(UpperFrame), RootTickResolution, RootDisplayRate).FrameNumber;
				const FFrameNumber DisplayLower = FFrameRate::TransformTime(FFrameTime(LowerFrame), RootTickResolution, RootDisplayRate).FrameNumber;

				SequencePlayer->SetFrameRange(DisplayLower.Value, DisplayUpper.Value - DisplayLower.Value);
				SetTimeOfDay(CurrentTimeOfDay);
			}
		}
		else
		{
			UE_LOG(LogDaySequence, Warning, TEXT("Skipping SetTimePerCycle( %f hours ) to avoid overflowing playback range"), ClampedHours);
		}
	}
}

void ADaySequenceActor::UpdateRootSequence()
{
	OnPreUpdateRootSequence.Broadcast(this);
	InitializeRootSequence();
	OnPostUpdateRootSequence.Broadcast(this);
}

void ADaySequenceActor::InitializeRootSequence()
{
	if (IsRunningCookCommandlet())
	{
		return;
	}

	if (!SequenceTracks.IsEmpty())
	{
		SequenceTracks.Empty();
	}

	RootSequence = NewObject<UDaySequence>(this, NAME_None, RF_Transient);
	RootSequence->Initialize(RF_Transient);
	RootSequence->SetSequenceFlags(EMovieSceneSequenceFlags::Volatile);

	UMovieScene* MovieScene = RootSequence->GetMovieScene();
	const FFrameRate DisplayRate = MovieScene->GetDisplayRate();
	const FFrameRate TickResolution = MovieScene->GetTickResolution();

	const FFrameNumber TimePerCycleFrames = TimePerCycle.ToFrameNumber(DisplayRate);
	const float TimePerCycleSeconds = DisplayRate.AsSeconds(FFrameTime(TimePerCycleFrames));
	const int32 PlaybackDuration = TickResolution.AsFrameTime(TimePerCycleSeconds).FrameNumber.Value;
	MovieScene->SetPlaybackRange(FFrameNumber(0), PlaybackDuration, true);
#if WITH_EDITORONLY_DATA
	MovieScene->SetPlaybackRangeLocked(true);
#endif

	for (const TPair<FName, FDaySequenceAssetData>& Pair : DaySequences)
	{
		InitializeDaySequence(Pair.Key, Pair.Value);
	}

	OnPostInitializeRootSequence.Broadcast();
}

void ADaySequenceActor::SequencePlayerUpdated(float CurrentTime, float PreviousTime)
{
}

UDaySequenceTrack* ADaySequenceActor::InitializeDaySequence(const FName& SequenceName, const FDaySequenceAssetData& SequenceAsset)
{
	if (!RootSequence || !SequenceAsset.Sequence)
	{
		return nullptr;
	}

	UMovieScene* MovieScene = RootSequence->GetMovieScene();
	UDaySequenceTrack* Track = MovieScene->AddTrack<UDaySequenceTrack>();
	if (!Track)
	{
		UE_LOG(LogDaySequence, Warning, TEXT("Failed to create UDaySequenceTrack in ADaySequenceActor::InitializeDaySequence"));
		return nullptr;
	}

	Track->ClearFlags(RF_Transactional);
	Track->SetFlags(RF_Transient);

	UMovieSceneSubSection* SubSection = Track->AddSequence(SequenceAsset.Sequence, FFrameNumber(0), MovieScene->GetPlaybackRange().GetUpperBoundValue().Value);
	if (SubSection)
	{
		FitSubSectionToRootSequence(SubSection);
		SubSection->SetIsLocked(true);
		SubSection->Parameters.HierarchicalBias = SequenceAsset.Bias;
	}

	if (SequenceAsset.bMuted)
	{
		MovieScene->MarkAsChanged();
#if WITH_EDITORONLY_DATA
		MovieScene->GetMuteNodes().AddUnique(Track->GetName());
#endif
		Track->MarkAsChanged();
		Track->SetEvalDisabled(true);
	}

	if (!SequenceTracks.Contains(SequenceName))
	{
		SequenceTracks.Add(SequenceName, Track);
		return Track;
	}

	UE_LOG(LogDaySequence, Warning, TEXT("SubSequence key (%s) already exists. Overwriting."), *SequenceName.ToString());
	SequenceTracks[SequenceName] = Track;
	return Track;
}

void ADaySequenceActor::FitSubSectionToRootSequence(UMovieSceneSubSection* SubSection)
{
	if (!SubSection || !RootSequence)
	{
		return;
	}

	UMovieSceneSequence* SubSequence = SubSection->GetSequence();
	if (!SubSequence)
	{
		return;
	}

	UMovieScene* SubMovieScene = SubSequence->GetMovieScene();
	const int32 SubDuration = UE::MovieScene::DiscreteSize(SubMovieScene->GetPlaybackRange());

	UMovieScene* OuterMovieScene = SubSection->GetTypedOuter<UDaySequenceTrack>()->GetTypedOuter<UMovieScene>();
	const FFrameNumber ScaledDuration = FFrameRate::TransformTime(FFrameTime(SubDuration), SubMovieScene->GetTickResolution(), OuterMovieScene->GetTickResolution()).FrameNumber;

	UMovieScene* RootMovieScene = RootSequence->GetMovieScene();
	const TRange<FFrameNumber> RootPlaybackRange = RootMovieScene->GetPlaybackRange();

	SubSection->MarkAsChanged();
	SubSection->Parameters.TimeScale = (float)ScaledDuration.Value / (float)RootPlaybackRange.GetUpperBoundValue().Value;
	SubSection->SetRange(RootPlaybackRange);
}

void ADaySequenceActor::MuteSequence(FName SequenceKey, bool bState)
{
	const TWeakObjectPtr<UDaySequenceTrack>* TrackPtr = SequenceTracks.Find(SequenceKey);
	if (!TrackPtr || !TrackPtr->IsValid())
	{
		return;
	}

	UDaySequenceTrack* Track = TrackPtr->Get();
	if (Track && Track->IsEvalDisabled() != bState)
	{
		UMovieScene* MovieScene = RootSequence->GetMovieScene();
		MovieScene->MarkAsChanged();

#if WITH_EDITORONLY_DATA
		TArray<FString>& MuteNodes = MovieScene->GetMuteNodes();
		if (bState)
		{
			MuteNodes.AddUnique(Track->GetName());
		}
		else
		{
			MuteNodes.Remove(Track->GetName());
		}
#endif

		UE_LOG(LogDaySequence, Display, TEXT("MuteSequence (%s) = %d"), *SequenceKey.ToString(), bState);

		Track->MarkAsChanged();
		Track->SetEvalDisabled(bState);
	}
}

void ADaySequenceActor::Pause()
{
	if (RootSequence && GetFirstDaySequence() && SequencePlayer)
	{
		if (GetWorld()->IsGameWorld())
		{
			SequencePlayer->Pause();
		}
	}
}

void ADaySequenceActor::Play()
{
	if (RootSequence && GetFirstDaySequence() && SequencePlayer)
	{
		if (GetWorld()->IsGameWorld())
		{
			SequencePlayer->PlayLooping(-1);
		}
	}
}

void ADaySequenceActor::SetBias(FName SequenceKey, int32 Bias)
{
	const TWeakObjectPtr<UDaySequenceTrack>* TrackPtr = SequenceTracks.Find(SequenceKey);
	if (!TrackPtr || !TrackPtr->IsValid())
	{
		return;
	}

	if (UDaySequenceTrack* Track = TrackPtr->Get())
	{
		const TArray<UMovieSceneSection*> Sections = Track->GetAllSections();
		if (Sections.Num() > 0)
		{
			if (UMovieSceneSubSection* SubSection = Cast<UMovieSceneSubSection>(Sections[0]))
			{
				if (SubSection->Parameters.HierarchicalBias != Bias)
				{
					SubSection->MarkAsChanged();
					SubSection->Parameters.HierarchicalBias = Bias;
				}
			}
		}
	}
}

void ADaySequenceActor::SetDaySequence(FName SequenceName, UDaySequence* InDaySequence)
{
	if (SequencePlayer && !SequencePlayer->IsPlaying())
	{
		if (InDaySequence)
		{
			if (FDaySequenceAssetData* AssetData = DaySequences.Find(SequenceName))
			{
				AssetData->Sequence = InDaySequence;
			}
			else
			{
				FDaySequenceAssetData NewAssetData;
				NewAssetData.Sequence = InDaySequence;
				NewAssetData.Bias = 100;
				NewAssetData.bMuted = false;
				DaySequences.Add(SequenceName, NewAssetData);
			}

			ReinitializePlayer();
		}
		else if (DaySequences.Contains(SequenceName))
		{
			DaySequences.Remove(SequenceName);
			ReinitializePlayer();
		}
	}
}

void ADaySequenceActor::RemoveStaticTimeOfDay(bool bResumeFromStaticTime)
{
	TSharedPtr<FDaySequenceStaticTimeController> StaticController = StaticTimeOfDay.Pin();
	if (StaticController.IsValid())
	{
		if (bResumeFromStaticTime)
		{
			if (StaticController->InnerController.IsValid())
			{
				StaticController->InnerController->Reset(SequencePlayer->GetCurrentTime());
			}
		}

		SequencePlayer->SetTimeController(StaticController->InnerController);
		SequencePlayer->SetIgnorePlaybackReplication(false);

#if WITH_EDITORONLY_DATA
		if (GetWorld() && GetWorld()->WorldType == EWorldType::Editor && !bResumeFromStaticTime)
		{
			TimeOfDayPreview = StaticController->SavedTimeOfDayPreview;
			GetTimeOfDayPreview();
			OnTimeOfDayPreviewChangedNative.Broadcast();
		}
#endif

		StaticTimeOfDay.Reset();
	}
}

void ADaySequenceActor::SetStaticTimeOfDay(float InHours)
{
	const FFrameRate DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();

	const float DayRatio = InHours / GetDayLength();
	const float CycleFraction = DayRatio - FMath::FloorToFloat(DayRatio);

	const FFrameNumber TimePerCycleFrames = TimePerCycle.ToFrameNumber(DisplayRate);
	const float TimePerCycleSeconds = DisplayRate.AsSeconds(FFrameTime(TimePerCycleFrames));
	const FFrameTime StaticFrameTime = DisplayRate.AsFrameTime(TimePerCycleSeconds * CycleFraction);

	TSharedPtr<FDaySequenceStaticTimeController> StaticController = StaticTimeOfDay.Pin();
	if (StaticController.IsValid())
	{
		StaticController->StaticFrameTime = StaticFrameTime;
		StaticController->StaticTimeOfDay = InHours;
	}
	else
	{
		TSharedPtr<FMovieSceneTimeController> PreviousController = SequencePlayer->GetTimeController();
		TSharedRef<FDaySequenceStaticTimeController> NewController = MakeShared<FDaySequenceStaticTimeController>(StaticFrameTime, PreviousController);
		NewController->StaticTimeOfDay = InHours;
#if WITH_EDITORONLY_DATA
		NewController->SavedTimeOfDayPreview = TimeOfDayPreview;
#endif
		SequencePlayer->SetTimeController(NewController);
		SequencePlayer->SetIgnorePlaybackReplication(true);
		StaticTimeOfDay = NewController;
	}

#if WITH_EDITORONLY_DATA
	UpdateTimeOfDayPreview(InHours);
#endif
}

bool ADaySequenceActor::HasStaticTimeOfDay() const
{
	TSharedPtr<FDaySequenceStaticTimeController> StaticController = StaticTimeOfDay.Pin();
	return StaticController.IsValid();
}

#if WITH_EDITORONLY_DATA
void ADaySequenceActor::UpdateTimeOfDayPreview(float InHours)
{
	const float DayRatio = InHours / GetDayLength();
	const float CycleFraction = DayRatio - FMath::FloorToFloat(DayRatio);
	const float WrappedHours = GetDayLength() * CycleFraction;

	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	const FTimecode NewTimeOfDayPreview = HoursToTimecode(WrappedHours * 3600.0f, DisplayRate);
	if (NewTimeOfDayPreview.Hours != TimeOfDayPreview.Hours
		|| NewTimeOfDayPreview.Minutes != TimeOfDayPreview.Minutes
		|| NewTimeOfDayPreview.Seconds != TimeOfDayPreview.Seconds
		|| NewTimeOfDayPreview.Frames != TimeOfDayPreview.Frames)
	{
		TimeOfDayPreview = NewTimeOfDayPreview;
		OnTimeOfDayPreviewChangedNative.Broadcast();
		OnTimeOfDayPreviewChanged.Broadcast(WrappedHours);
	}
}
#endif

FDaySequenceStaticTimeController::FDaySequenceStaticTimeController(FFrameTime InStaticFrameTime, TSharedPtr<FMovieSceneTimeController> InInnerController)
	: InnerController(InInnerController)
	, StaticTimeOfDay(0.0f)
	, StaticFrameTime(InStaticFrameTime)
{
}

void FDaySequenceStaticTimeController::OnTick(float DeltaSeconds, float InPlayRate)
{
	if (InnerController.IsValid())
	{
		InnerController->Tick(DeltaSeconds, InPlayRate);
	}
}

void FDaySequenceStaticTimeController::OnStartPlaying(const FQualifiedFrameTime& InStartTime)
{
	if (InnerController.IsValid())
	{
		InnerController->StartPlaying(InStartTime);
	}
}

void FDaySequenceStaticTimeController::OnStopPlaying(const FQualifiedFrameTime& InStopTime)
{
	if (InnerController.IsValid())
	{
		InnerController->StopPlaying(InStopTime);
	}
}

FFrameTime FDaySequenceStaticTimeController::OnRequestCurrentTime(const FQualifiedFrameTime& InCurrentTime, float InPlayRate)
{
	return StaticFrameTime;
}

void ADaySequenceActor::AddDebugCategory(const FName& Category, FDaySequenceDebugDrawFunction DrawFunction)
{
	if (ensure(!DebugCategories.Contains(Category)))
	{
		FDaySequenceDebugCategory NewCategory;
		NewCategory.DrawFunction = MoveTemp(DrawFunction);
		DebugCategories.Add(Category, MoveTemp(NewCategory));
	}
}

bool ADaySequenceActor::HasDebugCategory(const FName& Category) const
{
	return DebugCategories.Contains(Category);
}

void ADaySequenceActor::AddDebugEntry(const TWeakPtr<FDaySequenceDebugEntry>& Entry, const FName& Category)
{
	FDaySequenceDebugCategory* DebugCategory = DebugCategories.Find(Category);
	if (ensure(DebugCategory))
	{
		const bool bAlreadyAdded = DebugCategory->Entries.ContainsByPredicate([&Entry](const TWeakPtr<FDaySequenceDebugEntry>& Existing)
		{
			return Existing.Pin().Get() == Entry.Pin().Get();
		});

		if (!bAlreadyAdded)
		{
			DebugCategory->Entries.Add(Entry);
		}
	}
}

void ADaySequenceActor::RemoveDebugEntry(const TWeakPtr<FDaySequenceDebugEntry>& Entry, const FName& Category)
{
	FDaySequenceDebugCategory* DebugCategory = DebugCategories.Find(Category);
	if (ensure(DebugCategory))
	{
		DebugCategory->Entries.RemoveAll([&Entry](const TWeakPtr<FDaySequenceDebugEntry>& Existing)
		{
			return Existing.Pin().Get() == Entry.Pin().Get();
		});
	}
}

void ADaySequenceActor::OnShowDebugInfo(AHUD* HUD, UCanvas* Canvas, const FDebugDisplayInfo& DisplayInfo, float& YL, float& YPos)
{
	if (Canvas)
	{
		if (!GEngine || GetLocalRole() == ROLE_Authority)
		{
			return;
		}

		for (TPair<FName, FDaySequenceDebugCategory>& Category : DebugCategories)
		{
			if (HUD->ShouldDisplayDebug(DaySequenceName) || HUD->ShouldDisplayDebug(Category.Key))
			{
				FDaySequenceDebugCategory& DebugCategory = Category.Value;

				TArray<TSharedPtr<FDaySequenceDebugData>> DebugData;
				DebugCategory.Entries.RemoveAll([](const TWeakPtr<FDaySequenceDebugEntry>& Entry)
				{
					return !Entry.IsValid();
				});

				for (const TWeakPtr<FDaySequenceDebugEntry>& Entry : DebugCategory.Entries)
				{
					TSharedPtr<FDaySequenceDebugEntry> PinnedEntry = Entry.Pin();
					DebugData.Add(PinnedEntry->GetData());
				}

				DebugCategory.DrawFunction(Canvas, DebugData, Category.Key.ToString());
			}
		}
	}
}

void ADaySequenceActor::SetReplicatePlayback(bool ReplicatePlayback)
{
	bReplicatePlayback = ReplicatePlayback;
	SetReplicates(bReplicatePlayback);
}

bool ADaySequenceActor::SetTimeOfDay(float InHours)
{
	UWorld* World = GetWorld();
	if (!RootSequence || !GetFirstDaySequence() || !SequencePlayer || !World || !World->IsGameWorld())
	{
		return false;
	}

	const FFrameRate DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();

	const float DayRatio = InHours / GetDayLength();
	const float CycleFraction = DayRatio - FMath::FloorToFloat(DayRatio);

	const FFrameNumber TimePerCycleFrames = TimePerCycle.ToFrameNumber(DisplayRate);
	const float TimePerCycleSeconds = DisplayRate.AsSeconds(FFrameTime(TimePerCycleFrames));
	const float TargetSeconds = TimePerCycleSeconds * CycleFraction;

	const FFrameTime TargetTime = DisplayRate.AsFrameTime(TargetSeconds);

	SequencePlayer->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(TargetTime, EUpdatePositionMethod::Play));
	return true;
}

#if WITH_EDITOR
void ADaySequenceActor::SetTimeOfDayPreview(float InHours)
{
	const float DayRatio = InHours / GetDayLength();
	const float CycleFraction = DayRatio - FMath::FloorToFloat(DayRatio);
	const float WrappedHours = GetDayLength() * CycleFraction;

	TOptional<FFrameRate> DisplayRate;
	if (RootSequence)
	{
		DisplayRate = RootSequence->GetMovieScene()->GetDisplayRate();
	}

	TimeOfDayPreview = HoursToTimecode(WrappedHours * 3600.0f, DisplayRate);

	OnTimeOfDayPreviewChangedNative.Broadcast();
	OnTimeOfDayPreviewChanged.Broadcast(WrappedHours);
}
#endif

void ADaySequenceActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ADaySequenceActor, SequencePlayer);
	DOREPLIFETIME(ADaySequenceActor, DayInterpCurve);
	DOREPLIFETIME(ADaySequenceActor, bUseInterpCurve);
}

bool ADaySequenceActor::RetrieveBindingOverrides(const FGuid& InBindingId, FMovieSceneSequenceID InSequenceID, TArray<UObject*, TInlineAllocator<1>>& OutObjects) const
{
	return BindingOverrides->LocateBoundObjects(InBindingId, InSequenceID, OutObjects);
}

UObject* ADaySequenceActor::GetInstanceData() const
{
	return nullptr;
}

#if WITH_EDITOR
UMovieSceneSequence* ADaySequenceActor::RetrieveOwnedSequence() const
{
	return RootSequence;
}

TSharedPtr<FStructOnScope> ADaySequenceActor::GetObjectPickerProxy(TSharedPtr<IPropertyHandle> ObjectPropertyHandle)
{
	TSharedRef<FStructOnScope> Struct = MakeShared<FStructOnScope>(FBoundActorProxy::StaticStruct());
	reinterpret_cast<FBoundActorProxy*>(Struct->GetStructMemory())->Initialize(ObjectPropertyHandle);
	return Struct;
}

void ADaySequenceActor::UpdateObjectFromProxy(FStructOnScope& Proxy, IPropertyHandle& ObjectPropertyHandle)
{
	UObject* BoundActor = reinterpret_cast<FBoundActorProxy*>(Proxy.GetStructMemory())->BoundActor;
	ObjectPropertyHandle.SetValue(BoundActor);
}
#endif
