// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceProjectSettings.h"

UDaySequenceProjectSettings::UDaySequenceProjectSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bDefaultLockEngineToDisplayRate(false)
	, DefaultDisplayRate(TEXT("30fps"))
	, DefaultTickResolution(TEXT("24000fps"))
	, DefaultClockSource(EUpdateClockSource::Tick)
{
}
