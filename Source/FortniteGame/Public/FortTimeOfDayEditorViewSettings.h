// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/MathFwd.h"
#include "UObject/ScriptInterface.h"
#include "TimeOfDay/FortDayPhase.h"
#include "FortTimeOfDayEditorViewSettings.generated.h"

class IFortTimeOfDayManagerInterface;
class UFortTimeOfDayWeatherComponent;
struct FPropertyChangedEvent;

USTRUCT()
struct FTimeOfDayEditorViewSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	bool PostEditChangeProperty(const FPropertyChangedEvent& PropertyChangedEvent, FName StructPropertyName, TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager);
#endif

#if WITH_EDITORONLY_DATA
	bool operator==(const FTimeOfDayEditorViewSettings& Other) const
	{
		return bUseSpecificTimeOfDayEditing == Other.bUseSpecificTimeOfDayEditing
			&& bPIEWithTimeFrozen == Other.bPIEWithTimeFrozen
			&& bUseOverrideLightAngle == Other.bUseOverrideLightAngle
			&& CurrentTimeOfDayEditing == Other.CurrentTimeOfDayEditing
			&& CurrentTimeOfDayEditingInHours == Other.CurrentTimeOfDayEditingInHours
			&& SpecificTimeOfDayEditing == Other.SpecificTimeOfDayEditing
			&& OverrideLightAngle == Other.OverrideLightAngle
			&& SpecificTimeOfDayEditingString == Other.SpecificTimeOfDayEditingString;
	}
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorSettings", meta=(EditCondition="!bUseSpecificTimeOfDayEditing"))
	EFortDayPhase CurrentTimeOfDayEditing = EFortDayPhase::Day;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(VisibleAnywhere, Category="TimeOfDayEditorSettings")
	float CurrentTimeOfDayEditingInHours = 13.0f;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorSettings", meta=(DisplayName="Use Specific Time Of Day In Editor"))
	bool bUseSpecificTimeOfDayEditing = false;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorSettings", meta=(DisplayName="Specific Time Of Day In Editor", EditCondition="bUseSpecificTimeOfDayEditing"))
	FString SpecificTimeOfDayEditingString = TEXT("06:00");
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorSettings", meta=(ClampMax="24", ClampMin="0", DisplayName="Specific Time Of Day In Editor Scrubber", EditCondition="bUseSpecificTimeOfDayEditing", UIMax="24", UIMin="0"))
	float SpecificTimeOfDayEditing = 6.0f;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorSettings", meta=(DisplayName="PIE With Time Frozen"))
	bool bPIEWithTimeFrozen = false;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	bool bUseOverrideLightAngle = false;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorSettings", meta=(editcondition="bUseOverrideLightAngle"))
	FRotator OverrideLightAngle = FRotator(238.0, -30.0, 0.0);
#endif

};

USTRUCT()
struct FTimeOfDayEditorWeatherSettings
{
	GENERATED_BODY()

public:
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorWeatherSettings")
	TSoftClassPtr<UFortTimeOfDayWeatherComponent> WeatherComponentOverride;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorWeatherSettings", meta=(ClampMin="-1.000000", UIMin="-1.000000"))
	int32 WeatherEventIndex = -1;
#endif

#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category="TimeOfDayEditorWeatherSettings", meta=(ClampMax="1.000000", ClampMin="0.000000", UIMax="1.000000", UIMin="0.000000"))
	float WeatherEventBlendPercentage = 1.0f;
#endif

};
