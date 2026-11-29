// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/FortUIZone.h"

void AFortUIZone::CloseFullScreenMap()
{
}

FName AFortUIZone::GetCurrentCursorModeAction()
{
	return FName();
}

void AFortUIZone::ToggleTargetInfo()
{
}

void AFortUIZone::ToggleTargetInfoAI()
{
}

void AFortUIZone::ToggleTargetInfoLock(bool bTraceComplex)
{
}

void AFortUIZone::ToggleTargetInfoPaths()
{
}

void AFortUIZone::ToggleTargetInfoSensing()
{
}

void AFortUIZone::ToggleTimeOfDayDebugInfo()
{
	bShowTimeOfDayDebugInfo = !bShowTimeOfDayDebugInfo;
}
