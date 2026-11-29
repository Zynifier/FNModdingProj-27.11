// Copyright Epic Games, Inc. All Rights Reserved.

#include "CaptureTeam/ATimeOfDayController_BlueprintBase.h"

ATimeOfDayController_BlueprintBase::ATimeOfDayController_BlueprintBase()
{
	bOverride_TimeOfDay = true;
	FogUseVolumetricFog = true;
	TimeOfDay = 12.0f;
	DirectionalLightAngle = FVector(0.0, 238.0, -30.0);
	CloudSpeedMaster = 1.5f;
}
