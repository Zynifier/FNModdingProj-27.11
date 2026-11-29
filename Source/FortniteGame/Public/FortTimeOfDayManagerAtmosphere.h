// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FortTimeOfDayManager.h"
#include "FortTimeOfDayManagerAtmosphere.generated.h"

class USkyAtmosphereComponent;

UCLASS(BlueprintType, Blueprintable, HideCategories=("Input", "Transformation", "Collision", "Rendering", "HLOD", "WorldPartition", "DataLayers"), ShowCategories=("Input|MouseInput", "Input|TouchInput"), ClassGroup=("Fog"))
class AFortTimeOfDayManagerAtmosphere : public AFortTimeOfDayManager
{
	GENERATED_BODY()

public:
	AFortTimeOfDayManagerAtmosphere(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostLoad() override;
#if WITH_EDITOR
	virtual void UpdateLightingForEditor() override;
#endif
	virtual void UpdateLightingForTimeOfDay(float DeltaSeconds) override;

private:
	void UpdateSkyAtmosphere(const FSkyAtmosphereValues& Values);
	void UpdateSkyAtmosphereForTimeOfDay(const FSkyAtmosphereValues& Prev, const FSkyAtmosphereValues& Next, float Alpha);
	void ApplySkyAtmosphereValues(const FSkyAtmosphereValues& Values);
	void UpdateSkyAtmosphereSunDirection();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<USkyAtmosphereComponent> SkyAtmosphereComponent;

};

