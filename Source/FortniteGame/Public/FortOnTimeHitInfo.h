// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TimeOfDay/FortDayPhase.h"
#include "FortOnTimeHitInfo.generated.h"

UDELEGATE()
DECLARE_DYNAMIC_DELEGATE(FOnTimeHitCallback);

USTRUCT()
struct FOnTimeHitInfo
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FOnTimeHitCallback TimeCallback;

	float TimeOfDay = -1.0f;
	EFortDayPhase DayPhase = EFortDayPhase::Morning;
	bool bRecurring = false;
	bool bBlockTriggeringThisCycle = false;
	FGuid Handle;
	EFortDayPhasePrio::Type Prio = EFortDayPhasePrio::Default;

};

