// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortniteVersionModule.h"
#include "FortReleaseVersionManager.h"
#include "Modules/ModuleManager.h"

void FFortniteVersionModule::StartupModule()
{
	ReleaseVersionManager = new FFortReleaseVersionManager();
}

void FFortniteVersionModule::ShutdownModule()
{
	delete ReleaseVersionManager;
	ReleaseVersionManager = nullptr;
}

IMPLEMENT_MODULE(FFortniteVersionModule, FortniteVersion);
