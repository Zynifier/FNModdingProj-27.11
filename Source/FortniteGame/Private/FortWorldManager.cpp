// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortWorldManager.h"
#include "FortniteGame.h"
#include "Net/UnrealNetwork.h"

void AFortWorldManager::OnRep_InitialGlobalWind()
{
}

void AFortWorldManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortWorldManager, InitialGlobalWind);
	DOREPLIFETIME(AFortWorldManager, FinalNumChosenBuildingFoundations);
	DOREPLIFETIME(AFortWorldManager, ChosenBuildingFoundations);
}

void AFortWorldManager::ResetLevelStreamingIfFailedToLoadAndWorldNotInitialized(const FName& PackageName)
{
	if (WorldManagerState != WMS_Running)
	{
		for (FFortLevelStreamingInfo& StreamingInfo : StreamedLevels)
		{
			if (StreamingInfo.PackageName == PackageName)
			{
				if (StreamingInfo.bFailedToLoad)
				{
					StreamingInfo.LevelState = LSS_Unloaded;
					StreamingInfo.bFailedToLoad = false;
					UE_LOG(LogFortWorld, Verbose, TEXT("Reset LevelStreamingInfo for late streaming level %s"), *PackageName.ToString());
				}
				return;
			}
		}

		UE_LOG(LogFortWorld, Verbose, TEXT("ResetLevelStreamingIfFailedToLoadAndWorldNotInitialized No level streaming package for %s"), *PackageName.ToString());
	}
}
