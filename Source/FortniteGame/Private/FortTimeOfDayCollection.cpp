// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortTimeOfDayCollection.h"
#include "GameFramework/Info.h"

void FFortTimeOfDayTheme::InitializeValidTimeOfDayManagers()
{
	ValidTimeOfDayManagers.Empty();

	for (UFortTimeOfDayCollection* TimeOfDayCollection : TimeOfDayCollections)
	{
		if (TimeOfDayCollection)
		{
			ValidTimeOfDayManagers.Append(TimeOfDayCollection->TimeOfDayManagers);
		}
	}

	ValidTimeOfDayManagers.Append(AdditionalTimeOfDayManagers);

	for (const TSoftClassPtr<AInfo>& ProhibitedTimeOfDayManager : ProhibitedTimeOfDayManagers)
	{
		ValidTimeOfDayManagers.RemoveSwap(ProhibitedTimeOfDayManager);
	}
}

TSoftClassPtr<AInfo> FFortTimeOfDayTheme::GetRandomTimeOfDayManager()
{
	if (ValidTimeOfDayManagers.Num() == 0)
	{
		InitializeValidTimeOfDayManagers();
	}

	if (ValidTimeOfDayManagers.Num() != 0)
	{
		return ValidTimeOfDayManagers[FMath::RandHelper(ValidTimeOfDayManagers.Num())];
	}

	return TSoftClassPtr<AInfo>();
}
