// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortPlaylist.h"
#include "GameFramework/Info.h"

TSubclassOf<AInfo> UFortPlaylist::GetTimeOfDayManagerClass() const
{
	return TimeOfDayManager.LoadSynchronous();
}
