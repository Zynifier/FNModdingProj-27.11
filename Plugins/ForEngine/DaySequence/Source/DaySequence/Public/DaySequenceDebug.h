// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

class UCanvas;

using FDaySequenceDebugData = TMap<FString, FString>;

struct FDaySequenceDebugEntry
{
	FDaySequenceDebugEntry(TFunction<bool()> InIsVisible, TFunction<TSharedPtr<FDaySequenceDebugData>()> InGetData)
		: IsVisible(MoveTemp(InIsVisible))
		, GetData(MoveTemp(InGetData))
	{
	}

	TFunction<bool()> IsVisible;

	TFunction<TSharedPtr<FDaySequenceDebugData>()> GetData;
};

using FDaySequenceDebugDrawFunction = TFunction<void(UCanvas*, const TArray<TSharedPtr<FDaySequenceDebugData>>&, const FString&)>;

struct FDaySequenceDebugCategory
{
	TArray<TWeakPtr<FDaySequenceDebugEntry>> Entries;

	FDaySequenceDebugDrawFunction DrawFunction;
};
