// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortDeterminismConfig.h"

int32 UFortDeterminismConfig::GetSkyPoiDeterministicSpawnIndex()
{
	return int32();
}

bool UFortDeterminismConfig::IsUsingBaseDefenseDeterminism()
{
	return false;
}

bool UFortDeterminismConfig::IsUsingNoMilkshake()
{
	return false;
}

bool UFortDeterminismConfig::IsUsingRadioTowerDeterminism()
{
	return false;
}

bool UFortDeterminismConfig::IsUsingWeatherDeterminism()
{
	static bool bUsingWeatherDeterminism = false;
	return bUsingWeatherDeterminism;
}
