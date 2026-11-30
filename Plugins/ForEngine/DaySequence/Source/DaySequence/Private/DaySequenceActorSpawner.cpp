// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceActorSpawner.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "IMovieScenePlayer.h"
#include "Misc/PackageName.h"
#include "MovieSceneFwd.h"
#include "MovieSceneSpawnable.h"
#include "Particles/ParticleSystemComponent.h"

static ULevelStreaming* FindStreamingLevelForSpawn(FName LevelName, UWorld* World)
{
	FString SafeLevelName = LevelName.ToString();

	if (FPackageName::IsShortPackageName(SafeLevelName))
	{
		SafeLevelName.InsertAt(0, TEXT('/'));
	}

#if WITH_EDITOR
	if (GEngine)
	{
		const FWorldContext* WorldContext = GEngine->GetWorldContextFromWorld(World);
		if (WorldContext && WorldContext->PIEInstance != INDEX_NONE)
		{
			SafeLevelName = UWorld::ConvertToPIEPackageName(SafeLevelName, WorldContext->PIEInstance);
		}
	}
#endif

	for (ULevelStreaming* LevelStreaming : World->GetStreamingLevels())
	{
		if (LevelStreaming && LevelStreaming->GetWorldAssetPackageName().EndsWith(SafeLevelName, ESearchCase::IgnoreCase))
		{
			return LevelStreaming;
		}
	}

	return nullptr;
}

TSharedRef<IMovieSceneObjectSpawner> FDaySequenceActorSpawner::CreateObjectSpawner()
{
	return MakeShareable(new FDaySequenceActorSpawner);
}

UObject* FDaySequenceActorSpawner::SpawnObject(FMovieSceneSpawnable& Spawnable, FMovieSceneSequenceIDRef TemplateID, IMovieScenePlayer& Player)
{
	AActor* ObjectTemplate = Cast<AActor>(Spawnable.GetObjectTemplate());
	if (!ObjectTemplate)
	{
		return nullptr;
	}

	if (!ensure(!ObjectTemplate->GetClass()->HasAnyClassFlags(CLASS_NewerVersionExists)))
	{
		return nullptr;
	}

	UWorld* WorldContext = Cast<UWorld>(Player.GetPlaybackContext());

	if (!Spawnable.LevelName.IsNone())
	{
		if (!WorldContext || WorldContext->GetFName() != Spawnable.LevelName)
		{
			ULevelStreaming* LevelStreaming = WorldContext ? FindStreamingLevelForSpawn(Spawnable.LevelName, WorldContext) : nullptr;
			UWorld* SubWorld = LevelStreaming ? LevelStreaming->GetWorldAsset().Get() : nullptr;
			if (SubWorld)
			{
				WorldContext = SubWorld;
			}
			else
			{
				UE_LOG(LogMovieScene, Warning, TEXT("Can't find sublevel '%s' to spawn '%s' into, defaulting to Persistent level"), *Spawnable.LevelName.ToString(), *Spawnable.GetName());
			}
		}
	}

	if (!WorldContext)
	{
		UE_LOG(LogMovieScene, Warning, TEXT("Can't find world to spawn '%s' into, defaulting to Persistent level"), *Spawnable.GetName());
		WorldContext = GWorld;
	}

	ULevel* Level = WorldContext->PersistentLevel;

	FName SpawnName;
	bool bNetAddressable = false;
	if (Spawnable.bNetAddressableName && WorldContext->WorldType != EWorldType::Editor && (IsRunningDedicatedServer() || WorldContext->GetNetMode() != NM_Standalone))
	{
		bNetAddressable = true;
		SpawnName = Spawnable.GetNetAddressableName(Player, TemplateID);
	}
	else
	{
		SpawnName = MakeUniqueObjectName(Level, ObjectTemplate->GetClass(), *Spawnable.GetName());
	}

	if (!SpawnName.IsNone())
	{
		UObject* ExistingObject = StaticFindObjectFast(nullptr, Level, SpawnName);
		if (ExistingObject)
		{
			const FName UniqueName = MakeUniqueObjectName(Level, ExistingObject->GetClass(), NAME_None);
			ExistingObject->Rename(*UniqueName.ToString(), nullptr, REN_ForceNoResetLoaders);
		}
	}

	FActorSpawnParameters SpawnInfo;
	SpawnInfo.Name = SpawnName;
	SpawnInfo.ObjectFlags = RF_Transient | RF_Transactional;
	SpawnInfo.bDeferConstruction = true;
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnInfo.Template = ObjectTemplate;
	SpawnInfo.OverrideLevel = Level;

	FTransform SpawnTransform;
	if (USceneComponent* RootComponent = ObjectTemplate->GetRootComponent())
	{
		SpawnTransform = FTransform(RootComponent->GetRelativeRotation(), RootComponent->GetRelativeLocation(), RootComponent->GetRelativeScale3D());
	}
	else
	{
		SpawnTransform = Spawnable.SpawnTransform;
	}

	for (UActorComponent* Component : ObjectTemplate->GetComponents())
	{
		if (UParticleSystemComponent* ParticleComponent = Cast<UParticleSystemComponent>(Component))
		{
			ParticleComponent->SetActiveFlag(false);
			ParticleComponent->bAutoActivate = false;
		}
	}

	AActor* SpawnedActor = WorldContext->SpawnActorAbsolute(ObjectTemplate->GetClass(), SpawnTransform, SpawnInfo);
	if (!SpawnedActor)
	{
		return nullptr;
	}

#if WITH_EDITORONLY_DATA
	SpawnedActor->bIsEditorPreviewActor = false;
#endif

	SpawnedActor->Tags.AddUnique(TEXT("SequencerActor"));

	if (bNetAddressable)
	{
		SpawnedActor->SetNetAddressable();
	}

	if (GIsEditor)
	{
		SpawnedActor->SetFlags(RF_Transactional);
		for (UActorComponent* Component : SpawnedActor->GetComponents())
		{
			if (Component)
			{
				Component->SetFlags(RF_Transactional);
			}
		}
	}

	SpawnedActor->FinishSpawning(SpawnTransform, true);

#if WITH_EDITOR
	if (WorldContext->WorldType == EWorldType::Editor)
	{
		SpawnedActor->SetActorLabel(Spawnable.GetName());
	}
#endif

	return SpawnedActor;
}

void FDaySequenceActorSpawner::DestroySpawnedObject(UObject& Object)
{
	AActor* Actor = Cast<AActor>(&Object);
	if (!ensure(Actor))
	{
		return;
	}

	if (GIsEditor)
	{
		Actor->ClearFlags(RF_Transactional);
		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (Component)
			{
				Component->ClearFlags(RF_Transactional);
			}
		}
	}

	UWorld* World = Actor->GetWorld();
	if (World)
	{
		World->EditorDestroyActor(Actor, false);
	}
}

#if WITH_EDITOR
TValueOrError<FNewSpawnable, FText> FDaySequenceActorSpawner::CreateNewSpawnableType(UObject& SourceObject, UMovieScene& OwnerMovieScene, UActorFactory* ActorFactory)
{
	return MakeError(NSLOCTEXT("IMovieSceneObjectSpawner", "NotSupported", "Not supported"));
}
#endif
