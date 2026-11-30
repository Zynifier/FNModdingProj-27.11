// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Misc/Guid.h"
#include "DaySequenceBindingReference.generated.h"

class UObject;

USTRUCT()
struct FDaySequenceBindingReference
{
	GENERATED_BODY()

	FDaySequenceBindingReference()
	{
	}

	FDaySequenceBindingReference(UObject* InObject, UObject* InContext);

	UObject* Resolve(UObject* InContext) const;

	bool operator==(const FDaySequenceBindingReference& Other) const;

#if WITH_EDITORONLY_DATA
	void UpgradeLegacyReference();
#endif

private:
	UPROPERTY()
	TSoftObjectPtr<UObject> ExternalObjectPath;

	UPROPERTY()
	FString ObjectPath;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TSoftClassPtr<UObject> ObjectClass_DEPRECATED;
#endif
};

USTRUCT()
struct FDaySequenceBindingReferenceArray
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<FDaySequenceBindingReference> References;
};

USTRUCT()
struct FDaySequenceBindingReferences
{
	GENERATED_BODY()

public:
	void AddBinding(const FGuid& ObjectId, UObject* InObject, UObject* InContext);

	void RemoveBinding(const FGuid& ObjectId);

	void RemoveObjects(const FGuid& ObjectId, const TArray<UObject*>& InObjects, UObject* InContext);

	void RemoveInvalidObjects(const FGuid& ObjectId, UObject* InContext);

	void RemoveInvalidBindings(const TSet<FGuid>& ValidBindingIDs);

	FGuid FindBindingFromObject(UObject* InObject, UObject* InContext) const;

	void ResolveBinding(const FGuid& ObjectId, UObject* InContext, TArray<UObject*, TInlineAllocator<1>>& OutObjects) const;

	const TSet<FGuid>& GetBoundAnimInstances() const
	{
		return AnimSequenceInstances;
	}

#if WITH_EDITORONLY_DATA
	void UpgradeLegacyReferences();
#endif

private:
	UPROPERTY()
	TMap<FGuid, FDaySequenceBindingReferenceArray> BindingIdToReferences;

	UPROPERTY()
	TSet<FGuid> AnimSequenceInstances;
};
