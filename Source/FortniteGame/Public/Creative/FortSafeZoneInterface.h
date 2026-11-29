// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FortSafeZoneInterface.generated.h"

enum class EAthenaGamePhaseStep : uint8;
enum class EFortSafeZoneState : uint8;

UINTERFACE(MinimalAPI, BlueprintType, meta=(CannotImplementInterfaceInBlueprint))
class UFortSafeZoneInterface : public UInterface
{
	GENERATED_BODY()
};

class IFortSafeZoneInterface
{
	GENERATED_BODY()

public:
	virtual ~IFortSafeZoneInterface() {}
	virtual bool UnknownVirtual_2() const { return false; }
	virtual bool UnknownVirtual_3() const { return false; }
	virtual EFortSafeZoneState GetSafeZoneState() const { return static_cast<EFortSafeZoneState>(0); }
	virtual bool UnknownVirtual_5() const { return false; }
	virtual EAthenaGamePhaseStep GetSafeZoneGamePhaseStep() const { return static_cast<EAthenaGamePhaseStep>(0); }
	virtual bool UnknownVirtual_7(EAthenaGamePhaseStep GamePhaseStep) const { return false; }
	virtual float GetSafeZoneGamePhaseStepTimeRemaining() const { return 0.0f; }
	virtual float GetSafeZoneRadius() const { return 0.0f; }
	virtual FVector GetSafeZoneCenter() const { return FVector::ZeroVector; }
	virtual float GetSafeZoneNextRadius() const { return 0.0f; }
	virtual FVector GetSafeZoneNextCenter() const { return FVector::ZeroVector; }
	virtual float GetSafeZoneNextNextRadius() const { return 0.0f; }
	virtual FVector GetSafeZoneNextNextCenter() const { return FVector::ZeroVector; }
	virtual float UnknownVirtual_15() const { return 0.0f; }
	virtual int32 GetNumSafeZonePhases() const { return 0; }
	virtual int32 GetCurrentSafeZonePhase() const { return -1; }
};
