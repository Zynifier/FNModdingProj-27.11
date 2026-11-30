// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceBindingReference.h"
#include "DaySequenceActor.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

FDaySequenceBindingReference::FDaySequenceBindingReference(UObject* InObject, UObject* InContext)
{
	if (InObject != InContext)
	{
		if (InObject->IsIn(InContext))
		{
			ObjectPath = InObject->GetPathName(InContext);
		}
		else
		{
			FString FullPath = InObject->GetPathName();

			UPackage* Package = InObject->GetOutermost();
			if (ensure(Package))
			{
#if WITH_EDITOR
				if (Package->GetPIEInstanceID() != INDEX_NONE)
				{
					FullPath.ReplaceInline(*FString::Printf(TEXT("UEDPIE_%d_"), Package->GetPIEInstanceID()), TEXT(""), ESearchCase::IgnoreCase);
				}
#endif
			}

			ExternalObjectPath = TSoftObjectPtr<UObject>(FSoftObjectPath(FullPath));
		}
	}
}

UObject* FDaySequenceBindingReference::Resolve(UObject* InContext) const
{
	if (!InContext)
	{
		return nullptr;
	}

	if (ExternalObjectPath.IsNull())
	{
		if (ObjectPath.IsEmpty())
		{
			if (!ensure(InContext->IsA(ADaySequenceActor::StaticClass())))
			{
				return nullptr;
			}
			return InContext;
		}

		if (!IsGarbageCollectingAndLockingUObjectHashTables() && !IsEngineExitRequested())
		{
			return FindObject<UObject>(InContext, *ObjectPath, false);
		}
		return nullptr;
	}

	FSoftObjectPath ResolvePath = ExternalObjectPath.ToSoftObjectPath();
	ResolvePath.PreSavePath();
#if WITH_EDITOR
	FTemporaryPlayInEditorIDOverride PIEIDOverride(InContext->GetOutermost()->GetPIEInstanceID());
#endif
	return ResolvePath.ResolveObject();
}

bool FDaySequenceBindingReference::operator==(const FDaySequenceBindingReference& Other) const
{
	return ExternalObjectPath == Other.ExternalObjectPath && ObjectPath == Other.ObjectPath;
}

#if WITH_EDITORONLY_DATA
void FDaySequenceBindingReference::UpgradeLegacyReference()
{
	UObject* Object = ExternalObjectPath.Get();
	if (!Object && !ExternalObjectPath.IsNull())
	{
		Object = ExternalObjectPath.LoadSynchronous();
	}

	if (Object && Object->IsA(ADaySequenceActor::StaticClass()))
	{
		ObjectPath.Empty();
		ExternalObjectPath.Reset();
		ObjectClass_DEPRECATED.Reset();
	}
}
#endif

void FDaySequenceBindingReferences::AddBinding(const FGuid& ObjectId, UObject* InObject, UObject* InContext)
{
	if (InObject->IsA(UAnimInstance::StaticClass()))
	{
		AnimSequenceInstances.Add(ObjectId);
	}
	else
	{
		FDaySequenceBindingReferenceArray& ReferenceArray = BindingIdToReferences.FindOrAdd(ObjectId);
		ReferenceArray.References.Emplace(InObject, InContext);
	}
}

void FDaySequenceBindingReferences::RemoveBinding(const FGuid& ObjectId)
{
	BindingIdToReferences.Remove(ObjectId);
	AnimSequenceInstances.Remove(ObjectId);
}

void FDaySequenceBindingReferences::RemoveObjects(const FGuid& ObjectId, const TArray<UObject*>& InObjects, UObject* InContext)
{
	FDaySequenceBindingReferenceArray* ReferenceArray = BindingIdToReferences.Find(ObjectId);
	if (ReferenceArray)
	{
		for (int32 Index = 0; Index < ReferenceArray->References.Num();)
		{
			UObject* ResolvedObject = ReferenceArray->References[Index].Resolve(InContext);
			if (InObjects.Contains(ResolvedObject))
			{
				ReferenceArray->References.RemoveAt(Index);
			}
			else
			{
				++Index;
			}
		}
	}
}

void FDaySequenceBindingReferences::RemoveInvalidObjects(const FGuid& ObjectId, UObject* InContext)
{
	FDaySequenceBindingReferenceArray* ReferenceArray = BindingIdToReferences.Find(ObjectId);
	if (ReferenceArray)
	{
		for (int32 Index = 0; Index < ReferenceArray->References.Num();)
		{
			UObject* ResolvedObject = ReferenceArray->References[Index].Resolve(InContext);
			if (!ResolvedObject || ResolvedObject->HasAnyFlags(RF_BeginDestroyed | RF_FinishDestroyed))
			{
				ReferenceArray->References.RemoveAt(Index);
			}
			else
			{
				++Index;
			}
		}
	}
}

void FDaySequenceBindingReferences::RemoveInvalidBindings(const TSet<FGuid>& ValidBindingIDs)
{
	for (auto It = BindingIdToReferences.CreateIterator(); It; ++It)
	{
		if (!ValidBindingIDs.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}

	for (auto It = AnimSequenceInstances.CreateIterator(); It; ++It)
	{
		if (!ValidBindingIDs.Contains(*It))
		{
			It.RemoveCurrent();
		}
	}
}

FGuid FDaySequenceBindingReferences::FindBindingFromObject(UObject* InObject, UObject* InContext) const
{
	FDaySequenceBindingReference ObjectReference(InObject, InContext);

	for (const TPair<FGuid, FDaySequenceBindingReferenceArray>& Pair : BindingIdToReferences)
	{
		if (Pair.Value.References.Contains(ObjectReference))
		{
			return Pair.Key;
		}
	}

	return FGuid();
}

void FDaySequenceBindingReferences::ResolveBinding(const FGuid& ObjectId, UObject* InContext, TArray<UObject*, TInlineAllocator<1>>& OutObjects) const
{
	const FDaySequenceBindingReferenceArray* ReferenceArray = BindingIdToReferences.Find(ObjectId);
	if (ReferenceArray)
	{
		for (const FDaySequenceBindingReference& Reference : ReferenceArray->References)
		{
			UObject* ResolvedObject = Reference.Resolve(InContext);
			if (ResolvedObject && ResolvedObject->GetWorld())
			{
				OutObjects.Add(ResolvedObject);
			}
		}
	}
	else if (USkeletalMeshComponent* SkeletalMeshComponent = Cast<USkeletalMeshComponent>(InContext))
	{
		if (AnimSequenceInstances.Contains(ObjectId))
		{
			if (UAnimInstance* AnimInstance = SkeletalMeshComponent->GetAnimInstance())
			{
				OutObjects.Add(AnimInstance);
			}
		}
	}
}

#if WITH_EDITORONLY_DATA
void FDaySequenceBindingReferences::UpgradeLegacyReferences()
{
	for (TPair<FGuid, FDaySequenceBindingReferenceArray>& Pair : BindingIdToReferences)
	{
		for (FDaySequenceBindingReference& Reference : Pair.Value.References)
		{
			Reference.UpgradeLegacyReference();
		}
	}
}
#endif
