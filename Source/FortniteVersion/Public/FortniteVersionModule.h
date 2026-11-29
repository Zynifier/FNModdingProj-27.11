// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

class FFortReleaseVersionManager;

class FORTNITEVERSION_API FFortniteVersionModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	virtual bool IsGameModule() const override { return true; }

	virtual FFortReleaseVersionManager& GetFortReleaseVersionManager() { return *ReleaseVersionManager; }

private:
	FFortReleaseVersionManager* ReleaseVersionManager = nullptr;
};
