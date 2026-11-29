// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/Modifiers/FortAthenaMutator_TODOverride.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"

static float FogStartDistance = 200.0f;
static FAutoConsoleVariableRef CVarFogStartDistance(
	TEXT("TODMutator.FogStartDistance"),
	FogStartDistance,
	TEXT("What the overriden fog start distance will be. Used to improve fog visuals for low end devices."),
	ECVF_Default);

static FLinearColor GetTODColor(EAthenaTODColor Color)
{
	switch (Color)
	{
	case EAthenaTODColor::Black:
		return FLinearColor::Black;
	case EAthenaTODColor::Red:
		return FLinearColor(1.0f, 0.2f, 0.2f, 1.0f);
	case EAthenaTODColor::Green:
		return FLinearColor(0.2f, 1.0f, 0.2f, 1.0f);
	case EAthenaTODColor::Blue:
		return FLinearColor(0.2f, 0.2f, 1.0f, 1.0f);
	case EAthenaTODColor::Yellow:
		return FLinearColor(1.0f, 1.0f, 0.2f, 1.0f);
	case EAthenaTODColor::Magenta:
		return FLinearColor(1.0f, 0.2f, 1.0f, 1.0f);
	case EAthenaTODColor::Cyan:
		return FLinearColor(0.2f, 1.0f, 1.0f, 1.0f);
	default:
		return FLinearColor::White;
	}
}

AFortAthenaMutator_TODOverride::AFortAthenaMutator_TODOverride(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PostProcessOverride = -1;
	bMutatesGameState = true;
	TimeOfDayOverride = EAthenaTimeOfDayOverride::NoOverride;
	TimeOverride = 11.0f;
	SpeedOverride = 60.0f;
}

EFortMutatorReturnValue AFortAthenaMutator_TODOverride::GetTimeOfDayOverride(bool& bOutOverrideTimeOfDay, bool& bOutRandomTimeOfDay, float& OutTimeOfDay, float& OutTimeOfDaySpeed)
{
	bOutOverrideTimeOfDay = TimeOfDayOverride != EAthenaTimeOfDayOverride::NoOverride;
	bOutRandomTimeOfDay = false;

	switch (TimeOfDayOverride)
	{
	case EAthenaTimeOfDayOverride::ForceDay:
		OutTimeOfDay = 12.0f;
		OutTimeOfDaySpeed = 0.0f;
		break;
	case EAthenaTimeOfDayOverride::ForceNight:
		OutTimeOfDay = 0.0f;
		OutTimeOfDaySpeed = 0.0f;
		break;
	case EAthenaTimeOfDayOverride::Custom:
		OutTimeOfDay = TimeOverride;
		OutTimeOfDaySpeed = SpeedOverride;
		break;
	case EAthenaTimeOfDayOverride::Hour0:
	case EAthenaTimeOfDayOverride::Hour1:
	case EAthenaTimeOfDayOverride::Hour2:
	case EAthenaTimeOfDayOverride::Hour3:
	case EAthenaTimeOfDayOverride::Hour4:
	case EAthenaTimeOfDayOverride::Hour5:
	case EAthenaTimeOfDayOverride::Hour6:
	case EAthenaTimeOfDayOverride::Hour7:
	case EAthenaTimeOfDayOverride::Hour8:
	case EAthenaTimeOfDayOverride::Hour9:
	case EAthenaTimeOfDayOverride::Hour10:
	case EAthenaTimeOfDayOverride::Hour11:
	case EAthenaTimeOfDayOverride::Hour12:
	case EAthenaTimeOfDayOverride::Hour13:
	case EAthenaTimeOfDayOverride::Hour14:
	case EAthenaTimeOfDayOverride::Hour15:
	case EAthenaTimeOfDayOverride::Hour16:
	case EAthenaTimeOfDayOverride::Hour17:
	case EAthenaTimeOfDayOverride::Hour18:
	case EAthenaTimeOfDayOverride::Hour19:
	case EAthenaTimeOfDayOverride::Hour20:
	case EAthenaTimeOfDayOverride::Hour21:
	case EAthenaTimeOfDayOverride::Hour22:
	case EAthenaTimeOfDayOverride::Hour23:
		OutTimeOfDay = (float)((int32)TimeOfDayOverride - (int32)EAthenaTimeOfDayOverride::Hour0);
		OutTimeOfDaySpeed = 0.0f;
		break;
	case EAthenaTimeOfDayOverride::Random:
		OutTimeOfDay = 0.0f;
		OutTimeOfDaySpeed = 0.0f;
		bOutRandomTimeOfDay = true;
		break;
	default:
		break;
	}

	return bOutOverrideTimeOfDay ? EFortMutatorReturnValue::OverrideReturn : EFortMutatorReturnValue::Ignore;
}

EFortMutatorReturnValue AFortAthenaMutator_TODOverride::GetLightingOverrides(TOptional<float>& OutLightIntensity, TOptional<FLinearColor>& OutLightColor, TOptional<float>& OutSkyLightIntensity, TOptional<FLinearColor>& OutSkyLightColor, TOptional<float>& OutFogDensity, TOptional<float>& OutFogStartDistance, TOptional<FLinearColor>& OutFogColor, TOptional<TSubclassOf<AActor>>& OutPostProcessActorClass)
{
	EFortMutatorReturnValue ReturnValue = EFortMutatorReturnValue::Ignore;

	if (LightIntensityOverride != EAthenaLightIntensityOverride::NoOverride)
	{
		const float IntensityStep = (float)((int32)LightIntensityOverride - 1);
		if (!OutLightIntensity.IsSet())
		{
			OutLightIntensity = IntensityStep * 0.6f;
		}
		if (!OutSkyLightIntensity.IsSet())
		{
			OutSkyLightIntensity = IntensityStep * 0.14f + 0.1f;
		}
		ReturnValue = EFortMutatorReturnValue::OverrideReturn;
	}

	if (LightColorOverride != EAthenaTODColor::NoOverride)
	{
		if (!OutLightColor.IsSet())
		{
			OutLightColor = GetTODColor(LightColorOverride);
			ReturnValue = EFortMutatorReturnValue::OverrideReturn;
		}
		if (!OutSkyLightColor.IsSet())
		{
			OutSkyLightColor = GetTODColor(LightColorOverride);
			ReturnValue = EFortMutatorReturnValue::OverrideReturn;
		}
	}

	if (FogDensityOverride != EAthenaFogDensityOverride::NoOverride)
	{
		if (!OutFogDensity.IsSet())
		{
			const float FogStep = (float)((int32)FogDensityOverride - 1);
			const float FogStepCubed = FogStep * FogStep * FogStep;
			OutFogDensity = FogStepCubed * FogStepCubed * 0.0000029990003f + 0.001f;
			if (!OutFogStartDistance.IsSet())
			{
				OutFogStartDistance = FogStartDistance;
			}
			ReturnValue = EFortMutatorReturnValue::OverrideReturn;
		}
	}

	if (FogColorOverride != EAthenaTODColor::NoOverride)
	{
		if (!OutFogColor.IsSet())
		{
			OutFogColor = GetTODColor(FogColorOverride);
			ReturnValue = EFortMutatorReturnValue::OverrideReturn;
		}
	}

	const int32 PostProcessIndex = PostProcessOverride - 1;
	if (PostProcessIndex >= 0 && !OutPostProcessActorClass.IsSet())
	{
		TArray<TSubclassOf<AActor>> PostProcessOverrideActorClasses;
		for (const TSoftClassPtr<AActor>& PostProcessOverrideActor : PostProcessOverrideActors)
		{
			PostProcessOverrideActorClasses.Add(PostProcessOverrideActor.Get());
		}

		if (ensure(PostProcessOverrideActorClasses.Num() > 0))
		{
			const TSubclassOf<AActor> PostProcessActorClass = PostProcessOverrideActorClasses[FMath::Clamp(PostProcessIndex, 0, PostProcessOverrideActorClasses.Num() - 1)];
			if (ensure(PostProcessActorClass))
			{
				OutPostProcessActorClass = PostProcessActorClass;
				ReturnValue = EFortMutatorReturnValue::OverrideReturn;
			}
		}
	}

	return ReturnValue;
}

float AFortAthenaMutator_TODOverride::GetFogStartDistance()
{
	return FogStartDistance;
}

TArray<FText> AFortAthenaMutator_TODOverride::GetTimeOfDayPhaseNames() const
{
	TArray<FText> PhaseNames;
	PhaseNames.Reserve(TimeOfDayPhases.Num());
	for (int32 PhaseIndex = 0; PhaseIndex < TimeOfDayPhases.Num(); ++PhaseIndex)
	{
		PhaseNames.Add(TimeOfDayPhases[PhaseIndex].DisplayName);
	}
	return PhaseNames;
}

TArray<FText> AFortAthenaMutator_TODOverride::GetTimeOfDaySpeedNames() const
{
	TArray<FText> SpeedNames;
	SpeedNames.Reserve(TimeOfDaySpeeds.Num());
	for (int32 SpeedIndex = 0; SpeedIndex < TimeOfDaySpeeds.Num(); ++SpeedIndex)
	{
		SpeedNames.Add(TimeOfDaySpeeds[SpeedIndex].DisplayName);
	}
	return SpeedNames;
}
