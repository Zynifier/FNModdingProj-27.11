// Copyright Epic Games, Inc. All Rights Reserved.

#include "Sound/Music/FortMusicTimeOfDayBank.h"
#include "Sound/Music/FortMusicAsset.h"
#include "TimeOfDay/FortDayPhase.h"

const UFortMusicAsset* UFortMusicTimeOfDayBank::GetAssetFromDayPhase(EFortDayPhase DayPhase) const
{
	return Assets[(uint8)DayPhase];
}
