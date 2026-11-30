// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequence.h"
#include "DaySequenceActor.h"
#include "DaySequenceDirector.h"
#include "DaySequenceModule.h"
#include "DaySequencePlayer.h"
#include "DaySequenceTrack.h"
#include "Animation/AnimInstance.h"
#include "Components/ActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "IMovieScenePlayer.h"
#include "IMovieSceneObjectSpawner.h"
#include "Misc/FrameRate.h"
#include "Modules/ModuleManager.h"
#include "MovieScene.h"
#include "MovieSceneFwd.h"
#include "MovieSceneCommonHelpers.h"
#include "MovieScenePossessable.h"
#include "MovieSceneSpawnable.h"
#include "Tracks/MovieScene3DAttachTrack.h"
#include "Tracks/MovieScene3DPathTrack.h"
#include "Tracks/MovieSceneAudioTrack.h"
#include "Tracks/MovieSceneCVarTrack.h"
#include "Tracks/MovieSceneDataLayerTrack.h"
#include "Tracks/MovieSceneEventTrack.h"
#include "Tracks/MovieSceneLevelVisibilityTrack.h"
#include "Tracks/MovieSceneMaterialParameterCollectionTrack.h"
#include "Tracks/MovieSceneSlomoTrack.h"
#include "Tracks/MovieSceneSpawnTrack.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITORONLY_DATA
#include "Engine/Blueprint.h"
#endif
#if __has_include("MovieSceneObjectCache.h")
#include "MovieSceneObjectCache.h"
#endif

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
	bParentContextsAreSignificant = true;
}

void UDaySequence::PostInitProperties()
{
	Super::PostInitProperties();

	if (MovieScene)
	{
		TSet<FGuid> ValidBindingIDs;

		for (int32 Index = 0; Index < MovieScene->GetSpawnableCount(); ++Index)
		{
			ValidBindingIDs.Add(MovieScene->GetSpawnable(Index).GetGuid());
		}

		for (int32 Index = 0; Index < MovieScene->GetPossessableCount(); ++Index)
		{
			ValidBindingIDs.Add(MovieScene->GetPossessable(Index).GetGuid());
		}

		BindingReferences.RemoveInvalidBindings(ValidBindingIDs);
	}
}

void UDaySequence::PostDuplicate(bool bDuplicateForPIE)
{
	Super::PostDuplicate(bDuplicateForPIE);

#if WITH_EDITORONLY_DATA
	if (DirectorBlueprint)
	{
		DirectorClass = DirectorBlueprint->GeneratedClass;
#if WITH_EDITOR
		DirectorBlueprint->OnCompiled().RemoveAll(this);
		DirectorBlueprint->OnCompiled().AddUObject(this, &UDaySequence::OnDirectorRecompiled);
#endif
	}
	else
	{
		DirectorClass = nullptr;
	}
#endif
}

void UDaySequence::PostLoad()
{
	Super::PostLoad();

#if WITH_EDITORONLY_DATA
	BindingReferences.UpgradeLegacyReferences();

	if (!DirectorBlueprint)
	{
		UBlueprint* Blueprint = FindObject<UBlueprint>(this, TEXT("SequenceDirector"));
		if (Blueprint)
		{
			DirectorBlueprint = Blueprint;
		}
	}

	if (DirectorBlueprint)
	{
		DirectorBlueprint->ClearFlags(RF_Standalone);
#if WITH_EDITOR
		DirectorBlueprint->OnCompiled().RemoveAll(this);
		DirectorBlueprint->OnCompiled().AddUObject(this, &UDaySequence::OnDirectorRecompiled);
#endif

		if (DirectorBlueprint->Rename(*GetDirectorBlueprintName(), nullptr, REN_Test | REN_DoNotDirty | REN_NonTransactional | REN_ForceNoResetLoaders))
		{
			DirectorBlueprint->Rename(*GetDirectorBlueprintName(), nullptr, REN_DoNotDirty | REN_NonTransactional | REN_ForceNoResetLoaders);
		}
	}
#endif

	TSet<FGuid> InvalidSpawnables;

	for (int32 Index = 0; Index < MovieScene->GetSpawnableCount(); ++Index)
	{
		FMovieSceneSpawnable& Spawnable = MovieScene->GetSpawnable(Index);

		if (!Spawnable.GetObjectTemplate())
		{
			if (Spawnable.GeneratedClass_DEPRECATED && Spawnable.GeneratedClass_DEPRECATED->ClassGeneratedBy)
			{
				const FName TemplateName = MakeUniqueObjectName(MovieScene, UObject::StaticClass(), Spawnable.GeneratedClass_DEPRECATED->ClassGeneratedBy->GetFName());

				UObject* NewTemplate = NewObject<UObject>(MovieScene, Spawnable.GeneratedClass_DEPRECATED->GetSuperClass(), TemplateName);
				Spawnable.CopyObjectTemplate(*NewTemplate, *this);
			}
		}

		if (!Spawnable.GetObjectTemplate())
		{
			InvalidSpawnables.Add(Spawnable.GetGuid());

			UE_LOG(LogDaySequence, Warning, TEXT("Spawnable '%s' with ID '%s' does not have a valid object template"), *Spawnable.GetName(), *Spawnable.GetGuid().ToString());
		}
	}
}

bool UDaySequence::Rename(const TCHAR* NewName, UObject* NewOuter, ERenameFlags Flags)
{
	const bool bResult = Super::Rename(NewName, NewOuter, Flags);

#if WITH_EDITORONLY_DATA
	if (DirectorBlueprint)
	{
		DirectorBlueprint->Rename(*GetDirectorBlueprintName(), this, Flags);
	}
#endif

	return bResult;
}

void UDaySequence::GetAssetRegistryTags(TArray<FAssetRegistryTag>& OutTags) const
{
#if WITH_EDITORONLY_DATA
	if (DirectorBlueprint)
	{
		DirectorBlueprint->GetAssetRegistryTags(OutTags);
	}
#endif

	Super::GetAssetRegistryTags(OutTags);
}

void UDaySequence::BindPossessableObject(const FGuid& ObjectId, UObject& PossessedObject, UObject* Context)
{
	if (Context)
	{
		BindingReferences.AddBinding(ObjectId, &PossessedObject, Context);
	}
}

bool UDaySequence::CanPossessObject(UObject& Object, UObject* InPlaybackContext) const
{
	return Object.IsA<AActor>() || Object.IsA<UActorComponent>() || Object.IsA<UAnimInstance>();
}

void UDaySequence::LocateBoundObjects(const FGuid& ObjectId, UObject* Context, TArray<UObject*, TInlineAllocator<1>>& OutObjects) const
{
	BindingReferences.ResolveBinding(ObjectId, Context, OutObjects);
}

FGuid UDaySequence::FindBindingFromObject(UObject* InObject, UObject* Context) const
{
	return BindingReferences.FindBindingFromObject(InObject, Context);
}

void UDaySequence::GatherExpiredObjects(const FMovieSceneObjectCache& InObjectCache, TArray<FGuid>& OutInvalidIDs) const
{
	for (const FGuid& ObjectId : BindingReferences.GetBoundAnimInstances())
	{
		for (TWeakObjectPtr<> WeakObject : InObjectCache.IterateBoundObjects(ObjectId))
		{
			UAnimInstance* AnimInstance = Cast<UAnimInstance>(WeakObject.Get());
			if (!AnimInstance || !AnimInstance->GetSkelMeshComponent() || AnimInstance->GetSkelMeshComponent()->GetAnimInstance() != AnimInstance)
			{
				OutInvalidIDs.Add(ObjectId);
			}
		}
	}
}

UMovieScene* UDaySequence::GetMovieScene() const
{
	return MovieScene;
}

UObject* UDaySequence::GetParentObject(UObject* Object) const
{
	if (UActorComponent* Component = Cast<UActorComponent>(Object))
	{
		return Component->GetOwner();
	}

	if (UAnimInstance* AnimInstance = Cast<UAnimInstance>(Object))
	{
		if (AnimInstance->GetWorld())
		{
			return AnimInstance->GetOwningComponent();
		}
	}

	return nullptr;
}

bool UDaySequence::AllowsSpawnableObjects() const
{
	return UMovieScene::IsTrackClassAllowed(UMovieSceneSpawnTrack::StaticClass());
}

void UDaySequence::UnbindPossessableObjects(const FGuid& ObjectId)
{
	BindingReferences.RemoveBinding(ObjectId);
}

void UDaySequence::UnbindObjects(const FGuid& ObjectId, const TArray<UObject*>& InObjects, UObject* Context)
{
	BindingReferences.RemoveObjects(ObjectId, InObjects, Context);
}

void UDaySequence::UnbindInvalidObjects(const FGuid& ObjectId, UObject* Context)
{
	BindingReferences.RemoveInvalidObjects(ObjectId, Context);
}

UObject* UDaySequence::MakeSpawnableTemplateFromInstance(UObject& InSourceObject, FName ObjectName)
{
	UObject* NewInstance = NewObject<UObject>(MovieScene, InSourceObject.GetClass(), ObjectName);

	UEngine::FCopyPropertiesForUnrelatedObjectsParams CopyParams;
	CopyParams.bNotifyObjectReplacement = false;
	CopyParams.bPreserveRootComponent = false;
	UEngine::CopyPropertiesForUnrelatedObjects(&InSourceObject, NewInstance, CopyParams);

	AActor* Actor = CastChecked<AActor>(NewInstance);
	if (Actor->GetAttachParentActor())
	{
		Actor->DetachFromActor(FDetachmentTransformRules::KeepRelativeTransform);
	}

	for (UActorComponent* Component : Actor->GetComponents())
	{
		if (Component)
		{
			Component->ClearFlags(RF_Transient);
		}
	}

	return NewInstance;
}

bool UDaySequence::CanRebindPossessable(const FMovieScenePossessable& InPossessable) const
{
	return !InPossessable.GetParent().IsValid();
}

bool UDaySequence::CanAnimateObject(UObject& InObject) const
{
	return InObject.IsA<AActor>() || InObject.IsA<UActorComponent>() || InObject.IsA<UAnimInstance>();
}

FGuid UDaySequence::CreatePossessable(UObject* ObjectToPossess)
{
	if (!ObjectToPossess)
	{
		return FGuid();
	}

	UWorld* World = ObjectToPossess->GetWorld();
	if (!World)
	{
		return FGuid();
	}

	AActor* Actor = Cast<AActor>(ObjectToPossess);

	UObject* ParentObject = GetParentObject(ObjectToPossess);
	FGuid ParentGuid;

	if (ParentObject)
	{
		ParentGuid = CreatePossessable(ParentObject);
		if (!ParentGuid.IsValid())
		{
			UE_LOG(LogDaySequence, Error, TEXT("Unable to possess object '%s' because it's parent could not be bound."), *ObjectToPossess->GetName());
			return FGuid();
		}
	}

	FString Name;
#if WITH_EDITOR
	Name = Actor ? Actor->GetActorLabel() : ObjectToPossess->GetName();
#else
	Name = ObjectToPossess->GetName();
#endif

	const FGuid NewGuid = MovieScene->AddPossessable(Name, ObjectToPossess->GetClass());

	UObject* Context = ParentObject;
	if (!ParentObject || !bParentContextsAreSignificant)
	{
		Context = World;
	}

	if (ParentGuid.IsValid())
	{
		FMovieScenePossessable* ThisPossessable = MovieScene->FindPossessable(NewGuid);
		if (ThisPossessable)
		{
			ThisPossessable->SetParent(ParentGuid, MovieScene);
		}

		FMovieSceneSpawnable* ParentSpawnable = MovieScene->FindSpawnable(ParentGuid);
		if (ParentSpawnable)
		{
			ParentSpawnable->AddChildPossessable(NewGuid);
		}
	}

	BindPossessableObject(NewGuid, *ObjectToPossess, Context);

	return NewGuid;
}

FGuid UDaySequence::CreateSpawnable(UObject* ObjectToSpawn)
{
	if (MovieScene && ObjectToSpawn)
	{
		TArray<TSharedRef<IMovieSceneObjectSpawner>> ObjectSpawners;
		IDaySequenceModule& DaySequenceModule = FModuleManager::LoadModuleChecked<IDaySequenceModule>("DaySequence");
		DaySequenceModule.GenerateObjectSpawners(ObjectSpawners);

#if WITH_EDITOR
		TValueOrError<FNewSpawnable, FText> Result = MakeError(FText());
		for (TSharedRef<IMovieSceneObjectSpawner> Spawner : ObjectSpawners)
		{
			Result = Spawner->CreateNewSpawnableType(*ObjectToSpawn, *MovieScene, nullptr);
			if (Result.IsValid())
			{
				break;
			}
		}

		if (Result.IsValid())
		{
			FNewSpawnable& NewSpawnable = Result.GetValue();

			NewSpawnable.Name = MovieSceneHelpers::MakeUniqueSpawnableName(MovieScene, NewSpawnable.Name);

			FGuid NewGuid = MovieScene->AddSpawnable(NewSpawnable.Name, *NewSpawnable.ObjectTemplate);

			UMovieSceneSpawnTrack* SpawnTrack = Cast<UMovieSceneSpawnTrack>(MovieScene->FindTrack(UMovieSceneSpawnTrack::StaticClass(), NewGuid));
			if (SpawnTrack)
			{
				SpawnTrack->AddSection(*SpawnTrack->CreateNewSection());
			}

			return NewGuid;
		}
#endif
	}

	return FGuid();
}

UObject* UDaySequence::CreateDirectorInstance(IMovieScenePlayer& Player, FMovieSceneSequenceID SequenceID)
{
	UDaySequencePlayer* DayPlayer = Cast<UDaySequencePlayer>(Player.AsUObject());
	UObject* Outer = DayPlayer;
	if (!DayPlayer)
	{
		Outer = Player.GetPlaybackContext();
	}

	if (!DirectorClass || !Outer || !DirectorClass->IsChildOf(UDaySequenceDirector::StaticClass()))
	{
		return nullptr;
	}

	FName DirectorName = *(GetFName().ToString() + TEXT("_Director"));
	DirectorName = MakeUniqueObjectName(Outer, DirectorClass, DirectorName);

	UDaySequenceDirector* NewDirector = NewObject<UDaySequenceDirector>(Outer, DirectorClass, DirectorName, RF_Transient);
	NewDirector->Player = DayPlayer;
	NewDirector->MovieScenePlayerIndex = Player.GetUniqueIndex();
	NewDirector->SubSequenceID = SequenceID.GetInternalValue();
	NewDirector->OnCreated();
	return NewDirector;
}

ETrackSupport UDaySequence::IsTrackSupported(TSubclassOf<UMovieSceneTrack> InTrackClass) const
{
	if (!UMovieScene::IsTrackClassAllowed(InTrackClass))
	{
		return ETrackSupport::NotSupported;
	}

	if (InTrackClass == UMovieScene3DAttachTrack::StaticClass()
		|| InTrackClass == UMovieScene3DPathTrack::StaticClass()
		|| InTrackClass == UMovieSceneAudioTrack::StaticClass()
		|| InTrackClass == UMovieSceneEventTrack::StaticClass()
		|| InTrackClass == UMovieSceneLevelVisibilityTrack::StaticClass()
		|| InTrackClass == UMovieSceneDataLayerTrack::StaticClass()
		|| InTrackClass == UMovieSceneMaterialParameterCollectionTrack::StaticClass()
		|| InTrackClass == UMovieSceneSlomoTrack::StaticClass()
		|| InTrackClass == UMovieSceneSpawnTrack::StaticClass()
		|| InTrackClass == UMovieSceneCVarTrack::StaticClass()
		|| InTrackClass == UDaySequenceTrack::StaticClass())
	{
		return ETrackSupport::Supported;
	}

	return ETrackSupport::Default;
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

void UDaySequence::Initialize()
{
	Initialize(RF_Transactional);
}

void UDaySequence::AddAssetUserData(UAssetUserData* InUserData)
{
	if (InUserData)
	{
		UAssetUserData* ExistingData = GetAssetUserDataOfClass(InUserData->GetClass());
		if (ExistingData)
		{
			AssetUserData.Remove(ExistingData);
		}
		AssetUserData.Add(InUserData);
	}
}

UAssetUserData* UDaySequence::GetAssetUserDataOfClass(TSubclassOf<UAssetUserData> InUserDataClass)
{
	for (int32 DataIdx = 0; DataIdx < AssetUserData.Num(); DataIdx++)
	{
		UAssetUserData* Datum = AssetUserData[DataIdx];
		if (Datum && Datum->IsA(InUserDataClass))
		{
			return Datum;
		}
	}
	return nullptr;
}

void UDaySequence::RemoveUserDataOfClass(TSubclassOf<UAssetUserData> InUserDataClass)
{
	for (int32 DataIdx = 0; DataIdx < AssetUserData.Num(); DataIdx++)
	{
		UAssetUserData* Datum = AssetUserData[DataIdx];
		if (Datum && Datum->IsA(InUserDataClass))
		{
			AssetUserData.RemoveAt(DataIdx);
			return;
		}
	}
}

const TArray<UAssetUserData*>* UDaySequence::GetAssetUserDataArray() const
{
	return &ToRawPtrTArrayUnsafe(AssetUserData);
}

#if WITH_EDITORONLY_DATA
#if WITH_EDITOR
void UDaySequence::OnDirectorRecompiled(UBlueprint* InCompiledBlueprint)
{
	ensure(InCompiledBlueprint == DirectorBlueprint);
	DirectorClass = InCompiledBlueprint->GeneratedClass;
	MarkAsChanged();
}
#endif

FString UDaySequence::GetDirectorBlueprintName() const
{
	return GetDisplayName().ToString() + TEXT(" (Director BP)");
}
#endif
