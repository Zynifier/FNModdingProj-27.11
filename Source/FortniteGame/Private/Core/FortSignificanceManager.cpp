// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/FortSignificanceManager.h"
#include "Athena/FortHLODStaticMeshActor.h"

static bool bHLODsVisible = true;

void UFortSignificanceManager::AddHLODActor(AFortHLODSMActor* HLODActor)
{
	HLODActors.Add(HLODActor);
}

void UFortSignificanceManager::RemoveHLODActor(AFortHLODSMActor* HLODActor)
{
	HLODActors.Remove(HLODActor);
}

bool UFortSignificanceManager::AreHLODsVisible()
{
	return bHLODsVisible;
}
