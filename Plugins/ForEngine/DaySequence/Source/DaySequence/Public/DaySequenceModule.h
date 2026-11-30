// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Modules/ModuleInterface.h"

class IMovieSceneObjectSpawner;

class IDaySequenceModule : public IModuleInterface
{
public:
	DECLARE_DELEGATE_RetVal(TSharedRef<IMovieSceneObjectSpawner>, FOnCreateMovieSceneObjectSpawner);

	virtual FDelegateHandle RegisterObjectSpawner(FOnCreateMovieSceneObjectSpawner InOnCreateMovieSceneObjectSpawner) = 0;

	virtual void UnregisterObjectSpawner(FDelegateHandle InHandle) = 0;

	virtual void GenerateObjectSpawners(TArray<TSharedRef<IMovieSceneObjectSpawner>>& OutSpawners) const = 0;
};

class DAYSEQUENCE_API FDaySequenceModuleBase : public IDaySequenceModule
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

	virtual FDelegateHandle RegisterObjectSpawner(FOnCreateMovieSceneObjectSpawner InOnCreateMovieSceneObjectSpawner) override;
	virtual void UnregisterObjectSpawner(FDelegateHandle InHandle) override;
	virtual void GenerateObjectSpawners(TArray<TSharedRef<IMovieSceneObjectSpawner>>& OutSpawners) const override;

private:
	TArray<FOnCreateMovieSceneObjectSpawner> OnCreateMovieSceneObjectSpawnerDelegates;

	FDelegateHandle OnCreateMovieSceneObjectSpawnerHandle;
};
