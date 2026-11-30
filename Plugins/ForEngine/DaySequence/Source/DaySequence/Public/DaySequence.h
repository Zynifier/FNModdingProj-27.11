// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/Interface_AssetUserData.h"
#include "MovieSceneSequence.h"
#include "DaySequenceBindingReference.h"
#include "DaySequence.generated.h"

class UAssetUserData;
class UBlueprint;
class UMovieScene;
class UObject;

UCLASS(BlueprintType, HideCategories=("Object"))
class DAYSEQUENCE_API UDaySequence : public UMovieSceneSequence, public IInterface_AssetUserData
{
	GENERATED_BODY()

public:
	UDaySequence(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostInitProperties() override;
	virtual void PostDuplicate(bool bDuplicateForPIE) override;
	virtual void PostLoad() override;
	virtual bool Rename(const TCHAR* NewName = nullptr, UObject* NewOuter = nullptr, ERenameFlags Flags = REN_None) override;
	virtual void GetAssetRegistryTags(TArray<FAssetRegistryTag>& OutTags) const override;

	virtual void BindPossessableObject(const FGuid& ObjectId, UObject& PossessedObject, UObject* Context) override;
	virtual bool CanPossessObject(UObject& Object, UObject* InPlaybackContext) const override;
	virtual void LocateBoundObjects(const FGuid& ObjectId, UObject* Context, TArray<UObject*, TInlineAllocator<1>>& OutObjects) const override;
	virtual FGuid FindBindingFromObject(UObject* InObject, UObject* Context) const override;
	virtual void GatherExpiredObjects(const FMovieSceneObjectCache& InObjectCache, TArray<FGuid>& OutInvalidIDs) const override;
	virtual UMovieScene* GetMovieScene() const override;
	virtual UObject* GetParentObject(UObject* Object) const override;
	virtual bool AllowsSpawnableObjects() const override;
	virtual void UnbindPossessableObjects(const FGuid& ObjectId) override;
	virtual void UnbindObjects(const FGuid& ObjectId, const TArray<UObject*>& InObjects, UObject* Context) override;
	virtual void UnbindInvalidObjects(const FGuid& ObjectId, UObject* Context) override;
	virtual UObject* MakeSpawnableTemplateFromInstance(UObject& InSourceObject, FName ObjectName) override;
	virtual bool CanRebindPossessable(const FMovieScenePossessable& InPossessable) const override;
	virtual bool CanAnimateObject(UObject& InObject) const override;
	virtual FGuid CreatePossessable(UObject* ObjectToPossess) override;
	virtual FGuid CreateSpawnable(UObject* ObjectToSpawn) override;
	virtual UObject* CreateDirectorInstance(IMovieScenePlayer& Player, FMovieSceneSequenceID SequenceID) override;
	virtual ETrackSupport IsTrackSupported(TSubclassOf<UMovieSceneTrack> InTrackClass) const override;

	virtual void Initialize(EObjectFlags Flags);
	virtual void Initialize();

	virtual void AddAssetUserData(UAssetUserData* InUserData) override;
	virtual void RemoveUserDataOfClass(TSubclassOf<UAssetUserData> InUserDataClass) override;
	virtual UAssetUserData* GetAssetUserDataOfClass(TSubclassOf<UAssetUserData> InUserDataClass) override;
	virtual const TArray<UAssetUserData*>* GetAssetUserDataArray() const override;

public:
	UPROPERTY(Export, meta=(EditInline="true"))
	TObjectPtr<UMovieScene> MovieScene;

protected:
	UPROPERTY()
	FDaySequenceBindingReferences BindingReferences;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<UBlueprint> DirectorBlueprint;
#endif

	UPROPERTY()
	TSubclassOf<UObject> DirectorClass;

	UPROPERTY(EditAnywhere, AdvancedDisplay, Instanced, Category="Animation")
	TArray<TObjectPtr<UAssetUserData>> AssetUserData;

#if WITH_EDITORONLY_DATA
private:
#if WITH_EDITOR
	void OnDirectorRecompiled(UBlueprint* InCompiledBlueprint);
#endif

	FString GetDirectorBlueprintName() const;
#endif
};
