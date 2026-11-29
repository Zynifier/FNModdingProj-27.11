// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortGameStateBase.h"
#include "Engine/World.h"
#include "FortniteGame.h"
#include "Net/UnrealNetwork.h"

TScriptInterface<IFortTimeOfDayManagerInterface> AFortGameStateBase::GetTimeOfDayManager() const
{
	return FortTimeOfDayManager;
}

void AFortGameStateBase::SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface> InTimeOfDayManager)
{
	AActor* OldTimeOfDayManager = Cast<AActor>(FortTimeOfDayManager.GetObject());
	AActor* NewTimeOfDayManager = Cast<AActor>(InTimeOfDayManager.GetObject());

	if (GetLocalRole() != ROLE_Authority)
	{
		UE_LOG(LogFortDayNight, VeryVerbose, TEXT("SetTimeOfDayManager: Called on non-authority, which cannot set the ToDM.  World is \"%s\", Current TimeOfDayManager: \"%s\"."), *GetNameSafe(GetWorld()), *GetNameSafe(OldTimeOfDayManager));
		return;
	}

	if (InTimeOfDayManager == FortTimeOfDayManager)
	{
		UE_LOG(LogFortDayNight, VeryVerbose, TEXT("SetTimeOfDayManager: World is \"%s\", TimeOfDayManager: \"%s\" is already set."), *GetNameSafe(GetWorld()), *GetNameSafe(OldTimeOfDayManager));
		return;
	}

	if (FortTimeOfDayManager && InTimeOfDayManager && IsValid(OldTimeOfDayManager))
	{
		if (!OldTimeOfDayManager->HasAnyFlags(RF_Transient))
		{
			if (UWorld* OldTimeOfDayManagerWorld = OldTimeOfDayManager->GetWorld())
			{
				ensureMsgf(false, TEXT("SetTimeOfDayManager: World is \"%s\", Destroying Old TimeOfDayManager: \"%s\" which was not transient."), *GetNameSafe(GetWorld()), *GetNameSafe(OldTimeOfDayManager));
				UE_LOG(LogFortDayNight, Warning, TEXT("SetTimeOfDayManager: World is \"%s\", Destroying Old TimeOfDayManager: \"%s\" which was not transient."), *GetNameSafe(GetWorld()), *GetNameSafe(OldTimeOfDayManager));
				OldTimeOfDayManagerWorld->DestroyActor(OldTimeOfDayManager);
			}
			else
			{
				UE_LOG(LogFortDayNight, Warning, TEXT("SetTimeOfDayManager: World is \"%s\", Old TimeOfDayManager: \"%s\" is not transient, but it has no world!  This should never happen.  Cannot destroy old ToDM.  Attempting to turn off its visibility since it should not be active."), *GetNameSafe(GetWorld()), *GetNameSafe(OldTimeOfDayManager));
				FortTimeOfDayManager->SetTimeOfDayManagerVisibility(false);
			}
		}
		else if (!NewTimeOfDayManager->HasAnyFlags(RF_Transient))
		{
			if (UWorld* NewTimeOfDayManagerWorld = NewTimeOfDayManager->GetWorld())
			{
				ensureMsgf(false, TEXT("SetTimeOfDayManager: World is \"%s\", Destroying 'New' TimeOfDayManager: \"%s\" which was not transient.  Will leave Old Time of Day Manager: \"%s\" in place."), *GetNameSafe(GetWorld()), *GetNameSafe(NewTimeOfDayManager), *GetNameSafe(OldTimeOfDayManager));
				UE_LOG(LogFortDayNight, Log, TEXT("SetTimeOfDayManager: World is \"%s\", Destroying 'New' TimeOfDayManager: \"%s\" which was not transient.  Will leave Old Time of Day Manager: \"%s\" in place."), *GetNameSafe(GetWorld()), *GetNameSafe(NewTimeOfDayManager), *GetNameSafe(OldTimeOfDayManager));
				NewTimeOfDayManagerWorld->DestroyActor(NewTimeOfDayManager);
			}
			else
			{
				UE_LOG(LogFortDayNight, Warning, TEXT("SetTimeOfDayManager: World is \"%s\", New TimeOfDayManager: \"%s\" is not transient, but it has no world!  This should never happen.  Cannot destroy new ToDM.  Attempting to turn off its visibility since it should not be active."), *GetNameSafe(GetWorld()), *GetNameSafe(OldTimeOfDayManager));
				InTimeOfDayManager->SetTimeOfDayManagerVisibility(false);
			}
			return;
		}
	}

	ForceNetUpdate();

	UE_LOG(LogFortDayNight, Log, TEXT("SetTimeOfDayManager: World is \"%s\", Old TimeOfDayManager: \"%s\", New TimeOfDayManager: \"%s\""), *GetNameSafe(GetWorld()), *GetNameSafe(OldTimeOfDayManager), *GetNameSafe(NewTimeOfDayManager));

	FortTimeOfDayManager = InTimeOfDayManager;
	OnRep_TimeOfDayManager();
}

void AFortGameStateBase::OnRep_TimeOfDayManager()
{
	OnTimeOfDayManagerChanged.Broadcast(FortTimeOfDayManager);
	HandleTimeOfDayManagerChanged();
}

void AFortGameStateBase::HandleTimeOfDayManagerChanged()
{
}

void AFortGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortGameStateBase, FortTimeOfDayManager);
}
