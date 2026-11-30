// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Info.h"
#include "IMovieScenePlaybackClient.h"
#include "Misc/FrameTime.h"
#include "Misc/Timecode.h"
#include "MovieSceneBindingOwnerInterface.h"
#include "MovieSceneTimeController.h"
#include "DaySequenceDebug.h"
#include "DaySequenceActor.generated.h"

class AHUD;
class UCanvas;
class UCurveFloat;
class UDaySequence;
class UDaySequencePlayer;
class UDaySequenceTrack;
class UMovieSceneBindingOverrides;
class UMovieSceneSequencePlayer;
class UMovieSceneSubSection;
class FDebugDisplayInfo;

DAYSEQUENCE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaySequence, Log, All);


class DAYSEQUENCE_API FDaySequenceStaticTimeController : public FMovieSceneTimeController
{
public:
	FDaySequenceStaticTimeController(FFrameTime InStaticFrameTime, TSharedPtr<FMovieSceneTimeController> InInnerController);

	TSharedPtr<FMovieSceneTimeController> InnerController;

	float StaticTimeOfDay;

	FFrameTime StaticFrameTime;

	FTimecode SavedTimeOfDayPreview;

protected:
	virtual void OnTick(float DeltaSeconds, float InPlayRate) override;
	virtual void OnStartPlaying(const FQualifiedFrameTime& InStartTime) override;
	virtual void OnStopPlaying(const FQualifiedFrameTime& InStopTime) override;
	virtual FFrameTime OnRequestCurrentTime(const FQualifiedFrameTime& InCurrentTime, float InPlayRate) override;
};
UDELEGATE()
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeOfDayPreviewChanged, float, Time);

USTRUCT()
struct FDaySequenceAssetData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category="Sequence", meta=(AllowedClasses="/Script/DaySequence.DaySequence"))
	TObjectPtr<UDaySequence> Sequence;

	UPROPERTY(EditAnywhere, Category="Sequence")
	int32 Bias;

	UPROPERTY(EditAnywhere, Category="Sequence")
	bool bMuted;

};

UCLASS(BlueprintType, Blueprintable, HideCategories=("Input", "Movement", "Collision", "Rendering", "HLOD", "WorldPartition", "DataLayers", "Transformation"), ShowCategories=("Input|MouseInput", "Input|TouchInput"))
class DAYSEQUENCE_API ADaySequenceActor : public AInfo, public IMovieScenePlaybackClient, public IMovieSceneBindingOwnerInterface
{
	GENERATED_BODY()

	friend class UDaySequenceModifierComponent;

	friend class ADaySequenceProvider;

public:
	ADaySequenceActor(const FObjectInitializer& ObjectInitializer);

	virtual void PostInitProperties() override;
	virtual void PostLoad() override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual bool CanChangeIsSpatiallyLoadedFlag() const override;
	virtual bool GetReferencedContentObjects(TArray<UObject*>& Objects) const override;
#endif
	virtual bool ReplicateSubobjects(UActorChannel* Channel, FOutBunch* Bunch, FReplicationFlags* RepFlags) override;
	virtual void RewindForReplay() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override;
	virtual void PostInitializeComponents() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UFUNCTION(BlueprintCallable, Category="Sequence")
	bool ContainsDaySequence(const UDaySequence* InDaySequence);

	UFUNCTION(BlueprintCallable, Category="Sequence")
	int32 GetBias(FName SequenceKey);

	UFUNCTION(BlueprintPure, Category="TimeOfDay")
	float GetDayLength() const;

	UFUNCTION(BlueprintPure, Category="Sequence")
	UDaySequence* GetDaySequence(FName SequenceName) const;

	UFUNCTION(BlueprintPure, Category="Sequence")
	UDaySequence* GetFirstDaySequence() const;

	UFUNCTION(BlueprintPure, Category="TimeOfDay")
	float GetInitialTimeOfDay() const;

	UFUNCTION(BlueprintPure, meta=(BlueprintGetter))
	UDaySequencePlayer* GetSequencePlayer() const;

	UFUNCTION(BlueprintPure, Category="TimeOfDay")
	float GetStaticTimeOfDay() const;

	UFUNCTION(BlueprintPure, Category="TimeOfDay")
	float GetTimeOfDay() const;

#if WITH_EDITOR
	UFUNCTION(BlueprintPure, Category="TimeOfDay")
	float GetTimeOfDayPreview() const;
#endif

	UFUNCTION(BlueprintPure, Category="TimeOfDay")
	float GetTimePerCycle() const;

	UFUNCTION(BlueprintPure, Category="TimeOfDay")
	bool HasStaticTimeOfDay() const;

	UFUNCTION(BlueprintCallable, Category="Sequence")
	bool IsMuteSequence(FName SequenceKey);

	UFUNCTION(BlueprintPure, Category="Playback")
	bool IsPaused() const;

	UFUNCTION(BlueprintPure, Category="Playback")
	bool IsPlaying() const;

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_SetTimePerCycle(float InHours);

	UFUNCTION(BlueprintCallable, Category="Sequence")
	void MuteSequence(FName SequenceKey, bool bState);

	UFUNCTION(BlueprintCallable, Category="Playback")
	void Pause();

	UFUNCTION(BlueprintCallable, Category="Playback")
	void Play();

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	void RemoveStaticTimeOfDay(bool bResumeFromStaticTime = false);

	UFUNCTION(BlueprintCallable, Category="Sequence")
	void SetBias(FName SequenceKey, int32 Bias);

	UFUNCTION(BlueprintCallable, Category="Sequence")
	void SetDaySequence(FName SequenceName, UDaySequence* InDaySequence);

	UFUNCTION(BlueprintCallable, meta=(BlueprintSetter))
	void SetReplicatePlayback(bool ReplicatePlayback);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	void SetStaticTimeOfDay(float InHours);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	bool SetTimeOfDay(float InHours);

#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	void SetTimeOfDayPreview(float InHours);
#endif

	TMulticastDelegate<void()> OnTimeOfDayPreviewChangedNative;

	UPROPERTY(BlueprintGetter=GetSequencePlayer, Transient, Replicated, Instanced, Category="Playback", meta=(ExposeFunctionCategories="Sequencer|Player"))
	TObjectPtr<UDaySequencePlayer> SequencePlayer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category="RuntimeDayCycle", meta=(DisplayAfter="bRunDayCycle", EditCondition="bUseInterpCurve"))
	TObjectPtr<UCurveFloat> DayInterpCurve;

	UPROPERTY(EditAnywhere, Category="Sequence")
	TMap<FName, FDaySequenceAssetData> DaySequences;

	UPROPERTY(BlueprintReadOnly, Instanced, Category="Sequence")
	TObjectPtr<UMovieSceneBindingOverrides> BindingOverrides;

	UPROPERTY(EditAnywhere, BlueprintSetter=SetReplicatePlayback, Category="Replication", meta=(DisplayName="Replicate Playback"))
	uint8 bReplicatePlayback : 1;

	virtual bool RetrieveBindingOverrides(const FGuid& InBindingId, FMovieSceneSequenceID InSequenceID, TArray<UObject*, TInlineAllocator<1>>& OutObjects) const override;

	virtual UObject* GetInstanceData() const override;

	virtual bool GetIsReplicatedPlayback() const override;

	void AddDebugCategory(const FName& Category, FDaySequenceDebugDrawFunction DrawFunction);

	bool HasDebugCategory(const FName& Category) const;

	void AddDebugEntry(const TWeakPtr<FDaySequenceDebugEntry>& Entry, const FName& Category);

	void RemoveDebugEntry(const TWeakPtr<FDaySequenceDebugEntry>& Entry, const FName& Category);

#if WITH_EDITOR
	virtual UMovieSceneSequence* RetrieveOwnedSequence() const override;

	virtual TSharedPtr<FStructOnScope> GetObjectPickerProxy(TSharedPtr<IPropertyHandle> ObjectPropertyHandle) override;

	virtual void UpdateObjectFromProxy(FStructOnScope& Proxy, IPropertyHandle& ObjectPropertyHandle) override;
#endif

protected:
	UPROPERTY(Transient)
	TObjectPtr<UDaySequence> RootSequence;

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Transient, NonTransactional, Category="Preview")
	FTimecode TimeOfDayPreview;
#endif

	UPROPERTY(EditAnywhere, Category="RuntimeDayCycle")
	bool bRunDayCycle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category="RuntimeDayCycle", meta=(InlineEditConditionToggle))
	bool bUseInterpCurve;

	UPROPERTY(EditAnywhere, Category="RuntimeDayCycle")
	FTimecode DayLength;

	UPROPERTY(EditAnywhere, Category="RuntimeDayCycle")
	FTimecode TimePerCycle;

	UPROPERTY(EditAnywhere, Category="RuntimeDayCycle")
	FTimecode InitialTimeOfDay;

	TWeakPtr<FDaySequenceStaticTimeController> StaticTimeOfDay;

#if WITH_EDITORONLY_DATA
	UPROPERTY(Transient, BlueprintAssignable, meta=(AllowPrivateAccess="true"))
	FOnTimeOfDayPreviewChanged OnTimeOfDayPreviewChanged;
#endif

	bool bRootSequenceUpdatePending;

	TMulticastDelegate<void()> OnPostInitializeRootSequence;

	FName DaySequenceName;

	TMap<FName, FDaySequenceDebugCategory> DebugCategories;

	TMulticastDelegate<void(int32)> OnDebugLevelChanged;

	int32 LastDebugLevel;

	TMap<FName, TWeakObjectPtr<UDaySequenceTrack>> SequenceTracks;

	virtual void UpdateRootSequence();

	virtual void InitializeRootSequence();

	virtual void SequencePlayerUpdated(float CurrentTime, float PreviousTime);

	UDaySequenceTrack* InitializeDaySequence(const FName& SequenceName, const FDaySequenceAssetData& SequenceAsset);

	void FitSubSectionToRootSequence(UMovieSceneSubSection* SubSection);

	void OnShowDebugInfo(AHUD* HUD, UCanvas* Canvas, const FDebugDisplayInfo& DisplayInfo, float& YL, float& YPos);

	void ReinitializePlayer();

#if WITH_EDITORONLY_DATA
	void UpdateTimeOfDayPreview(float InHours);
#endif

	float FrameTimeToTimeOfDay(const FFrameTime& FrameTime) const;

	void OnSequencePlayerUpdated(const UMovieSceneSequencePlayer& Player, FFrameTime CurrentTime, FFrameTime PreviousTime);

#if WITH_EDITOR
	void SetDayLengthFromHours(float Hours);

	void SetTimePerCycleFromHours(float Hours);
#endif

public:
	static TMulticastDelegate<void(ADaySequenceActor*)> OnPreUpdateRootSequence;

	static TMulticastDelegate<void(ADaySequenceActor*)> OnPostUpdateRootSequence;

};

