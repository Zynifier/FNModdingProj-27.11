// Copyright Epic Games, Inc. All Rights Reserved.

#include "Creative/FortCreativeStormShield.h"
#include "Net/UnrealNetwork.h"
#include "Athena/FortGameStateAthena.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

float AFortCreativeStormShield::GetServerTime() const
{
	return float();
}

void AFortCreativeStormShield::OnGamePhaseStepChanged()
{
}

void AFortCreativeStormShield::OnRep_GamePhaseStep()
{
}

void AFortCreativeStormShield::SetGamePhaseStep(const EAthenaGamePhaseStep NewGamePhaseStep)
{
}

void AFortCreativeStormShield::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortCreativeStormShield, GamePhaseStep);
	DOREPLIFETIME(AFortCreativeStormShield, NextTargetRadius);
	DOREPLIFETIME(AFortCreativeStormShield, NextTargetLocation);
	DOREPLIFETIME(AFortCreativeStormShield, NextNextTargetRadius);
	DOREPLIFETIME(AFortCreativeStormShield, NextNextTargetLocation);
	DOREPLIFETIME(AFortCreativeStormShield, InstancedServerTime);
}

bool AFortCreativeStormShield::UnknownVirtual_2() const
{
	return true;
}

bool AFortCreativeStormShield::UnknownVirtual_3() const
{
	return static_cast<uint8>(static_cast<uint8>(GetSafeZoneState()) - 1) <= 2;
}

EFortSafeZoneState AFortCreativeStormShield::GetSafeZoneState() const
{
	switch (GamePhaseStep)
	{
	case EAthenaGamePhaseStep::StormForming:
		return static_cast<EFortSafeZoneState>(1);
	case EAthenaGamePhaseStep::StormHolding:
		return static_cast<EFortSafeZoneState>(2);
	case EAthenaGamePhaseStep::StormShrinking:
		return static_cast<EFortSafeZoneState>(3);
	default:
		break;
	}
	return static_cast<EFortSafeZoneState>(0);
}

EAthenaGamePhaseStep AFortCreativeStormShield::GetSafeZoneGamePhaseStep() const
{
	return GamePhaseStep;
}

bool AFortCreativeStormShield::UnknownVirtual_7(EAthenaGamePhaseStep InGamePhaseStep) const
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return false;
	}

	AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(World->GetGameState());
	if (GameState == nullptr)
	{
		return false;
	}

	return !GameState->IsGamePhaseNotificationSkipped(InGamePhaseStep);
}

float AFortCreativeStormShield::GetSafeZoneGamePhaseStepTimeRemaining() const
{
	float Time;
	switch (GamePhaseStep)
	{
	case EAthenaGamePhaseStep::StormForming:
		Time = StartWaitTime;
		break;
	case EAthenaGamePhaseStep::StormHolding:
		Time = FinishDestroyTime;
		if (FMath::Abs(FinishDestroyTime - -1.0f) <= 0.00000001f)
		{
			Time = StartShrinkTime;
		}
		break;
	case EAthenaGamePhaseStep::StormShrinking:
		Time = FinishShrinkTime;
		break;
	default:
		return 0.0f;
	}
	return FMath::Max(Time - GetServerTime(), 0.0f);
}

float AFortCreativeStormShield::GetSafeZoneRadius() const
{
	if (GamePhaseStep == EAthenaGamePhaseStep::StormHolding || GamePhaseStep == EAthenaGamePhaseStep::StormShrinking)
	{
		return CurrentLocalRadius;
	}
	return MAX_flt;
}

FVector AFortCreativeStormShield::GetSafeZoneCenter() const
{
	if (GamePhaseStep == EAthenaGamePhaseStep::StormForming || GamePhaseStep == EAthenaGamePhaseStep::StormHolding || GamePhaseStep == EAthenaGamePhaseStep::StormShrinking)
	{
		return RootComponent ? RootComponent->GetComponentLocation() : FVector::ZeroVector;
	}
	return FVector(MAX_flt, MAX_flt, MAX_flt);
}

float AFortCreativeStormShield::GetSafeZoneNextRadius() const
{
	if (GamePhaseStep == EAthenaGamePhaseStep::StormForming)
	{
		return FMath::Abs(CurrentLocalRadius) > 0.00000001f ? CurrentLocalRadius : MAX_flt;
	}
	if (GamePhaseStep == EAthenaGamePhaseStep::StormHolding || GamePhaseStep == EAthenaGamePhaseStep::StormShrinking)
	{
		return FMath::Abs(NextTargetRadius) > 0.00000001f ? NextTargetRadius : MAX_flt;
	}
	return MAX_flt;
}

FVector AFortCreativeStormShield::GetSafeZoneNextCenter() const
{
	if (GamePhaseStep == EAthenaGamePhaseStep::StormForming)
	{
		return RootComponent ? RootComponent->GetComponentLocation() : FVector::ZeroVector;
	}
	if (GamePhaseStep == EAthenaGamePhaseStep::StormHolding || GamePhaseStep == EAthenaGamePhaseStep::StormShrinking)
	{
		return NextTargetLocation;
	}
	return FVector(MAX_flt, MAX_flt, MAX_flt);
}

float AFortCreativeStormShield::GetSafeZoneNextNextRadius() const
{
	if (GamePhaseStep == EAthenaGamePhaseStep::StormForming)
	{
		return FMath::Abs(CurrentLocalRadius) > 0.00000001f ? CurrentLocalRadius : MAX_flt;
	}
	if (GamePhaseStep == EAthenaGamePhaseStep::StormHolding || GamePhaseStep == EAthenaGamePhaseStep::StormShrinking)
	{
		return FMath::Abs(NextNextTargetRadius) > 0.00000001f ? NextNextTargetRadius : MAX_flt;
	}
	return MAX_flt;
}

FVector AFortCreativeStormShield::GetSafeZoneNextNextCenter() const
{
	if (GamePhaseStep == EAthenaGamePhaseStep::StormForming)
	{
		return RootComponent ? RootComponent->GetComponentLocation() : FVector::ZeroVector;
	}
	if (GamePhaseStep == EAthenaGamePhaseStep::StormHolding || GamePhaseStep == EAthenaGamePhaseStep::StormShrinking)
	{
		return NextNextTargetLocation;
	}
	return FVector(MAX_flt, MAX_flt, MAX_flt);
}

float AFortCreativeStormShield::UnknownVirtual_15() const
{
	if (GamePhaseStep == EAthenaGamePhaseStep::StormForming)
	{
		return MAX_flt;
	}
	return 0.0f;
}
