// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceSubsystem.h"
#include "DaySequenceActor.h"
#include "EngineUtils.h"
#include "Engine/World.h"

void UDaySequenceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
}

void UDaySequenceSubsystem::Deinitialize()
{
}

bool UDaySequenceSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::Editor || WorldType == EWorldType::PIE;
}

ADaySequenceActor* UDaySequenceSubsystem::GetDaySequenceActor() const
{
	for (TActorIterator<ADaySequenceActor> It(GetWorld()); It; ++It)
	{
		return *It;
	}

	return nullptr;
}
