// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortTimeOfDayManagerAtmosphere.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/FortTimeOfDayWeatherComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "UObject/UObjectGlobals.h"
#include "FortniteGame.h"
#include "TimeOfDay/FortDayPhaseInfoOverride.h"

AFortTimeOfDayManagerAtmosphere::AFortTimeOfDayManagerAtmosphere(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SkyAtmosphereComponent = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("SkyAtmosphereComponent"));
	SkyAtmosphereComponent->SetupAttachment(RootComponent);
}

void AFortTimeOfDayManagerAtmosphere::PostLoad()
{
	Super::PostLoad();

	if (DirectionalLightComponent)
	{
		DirectionalLightComponent->SetAtmosphereSunLight(true);
	}
}

void AFortTimeOfDayManagerAtmosphere::ApplySkyAtmosphereValues(const FSkyAtmosphereValues& Values)
{
	if (!SkyAtmosphereComponent)
	{
		return;
	}
	SkyAtmosphereComponent->SetRayleighScatteringScale(Values.RayleighScatteringScale);
	SkyAtmosphereComponent->SetRayleighScattering(Values.RayleighScattering);
	SkyAtmosphereComponent->SetRayleighExponentialDistribution(Values.RayleighExponentialDistribution);
	SkyAtmosphereComponent->SetMieScatteringScale(Values.MieScatteringScale);
	SkyAtmosphereComponent->SetMieScattering(Values.MieScattering);
	SkyAtmosphereComponent->SetMieAbsorptionScale(Values.MieAbsorptionScale);
	SkyAtmosphereComponent->SetMieAbsorption(Values.MieAbsorption);
	SkyAtmosphereComponent->SetMieAnisotropy(Values.MieAnisotropy);
	SkyAtmosphereComponent->SetMieExponentialDistribution(Values.MieExponentialDistribution);
	SkyAtmosphereComponent->SetOtherAbsorptionScale(Values.OtherAbsorptionScale);
	SkyAtmosphereComponent->SetOtherAbsorption(Values.OtherAbsorption);
	SkyAtmosphereComponent->SetSkyLuminanceFactor(Values.SkyLuminanceFactor);
	SkyAtmosphereComponent->SetAerialPespectiveViewDistanceScale(Values.AerialPespectiveViewDistanceScale);
	SkyAtmosphereComponent->SetHeightFogContribution(Values.HeightFogContribution);
}

void AFortTimeOfDayManagerAtmosphere::UpdateSkyAtmosphere(const FSkyAtmosphereValues& InValues)
{
	FSkyAtmosphereValues Values = InValues;
	if (WeatherComponent)
	{
		WeatherComponent->ModifySkyAtmosphereValues(Values, TimeOfDay);
	}
	if (DirectOverrides.bOverrideFogColor)
	{
		Values.HeightFogContribution = 0.0f;
	}
	ApplySkyAtmosphereValues(Values);
}

void AFortTimeOfDayManagerAtmosphere::UpdateSkyAtmosphereForTimeOfDay(const FSkyAtmosphereValues& Prev, const FSkyAtmosphereValues& Next, float Alpha)
{
	FSkyAtmosphereValues Values;
	Values.RayleighScatteringScale = (Next.RayleighScatteringScale - Prev.RayleighScatteringScale) * Alpha + Prev.RayleighScatteringScale;
	Values.RayleighScattering = FMath::Lerp(Prev.RayleighScattering, Next.RayleighScattering, Alpha);
	Values.RayleighExponentialDistribution = (Next.RayleighExponentialDistribution - Prev.RayleighExponentialDistribution) * Alpha + Prev.RayleighExponentialDistribution;
	Values.MieScatteringScale = (Next.MieScatteringScale - Prev.MieScatteringScale) * Alpha + Prev.MieScatteringScale;
	Values.MieScattering = FMath::Lerp(Prev.MieScattering, Next.MieScattering, Alpha);
	Values.MieAbsorptionScale = (Next.MieAbsorptionScale - Prev.MieAbsorptionScale) * Alpha + Prev.MieAbsorptionScale;
	Values.MieAbsorption = FMath::Lerp(Prev.MieAbsorption, Next.MieAbsorption, Alpha);
	Values.MieAnisotropy = (Next.MieAnisotropy - Prev.MieAnisotropy) * Alpha + Prev.MieAnisotropy;
	Values.MieExponentialDistribution = (Next.MieExponentialDistribution - Prev.MieExponentialDistribution) * Alpha + Prev.MieExponentialDistribution;
	Values.OtherAbsorptionScale = (Next.OtherAbsorptionScale - Prev.OtherAbsorptionScale) * Alpha + Prev.OtherAbsorptionScale;
	Values.OtherAbsorption = FMath::Lerp(Prev.OtherAbsorption, Next.OtherAbsorption, Alpha);
	Values.SkyLuminanceFactor = FMath::Lerp(Prev.SkyLuminanceFactor, Next.SkyLuminanceFactor, Alpha);
	Values.AerialPespectiveViewDistanceScale = (Next.AerialPespectiveViewDistanceScale - Prev.AerialPespectiveViewDistanceScale) * Alpha + Prev.AerialPespectiveViewDistanceScale;
	Values.HeightFogContribution = (Next.HeightFogContribution - Prev.HeightFogContribution) * Alpha + Prev.HeightFogContribution;
	if (WeatherComponent)
	{
		WeatherComponent->ModifySkyAtmosphereValues(Values, TimeOfDay);
	}
	ApplySkyAtmosphereValues(Values);
}

void AFortTimeOfDayManagerAtmosphere::UpdateSkyAtmosphereSunDirection()
{
	if (!bUseSkyAtmosphereRotationAndDivergence || !SkyAtmosphereComponent)
	{
		return;
	}
	if (IsRunningDedicatedServer() && (NetDriverName == NAME_None || NetDriverName == NAME_GameNetDriver))
	{
		return;
	}
	if (GetNetMode() == NM_DedicatedServer || !IsVisible())
	{
		return;
	}
	FVector SunDirection = FVector::ZeroVector;
	UWorld* World = GetWorld();
	if (MaterialParameterCollection && World)
	{
		if (UMaterialParameterCollectionInstance* Instance = World->GetParameterCollectionInstance(MaterialParameterCollection))
		{
			static const FName SunAndMoonAtmosphereDirectionalVector(TEXT("SunAndMoonAtmosphereDirectionalVector"));
			FLinearColor Value;
			Instance->GetVectorParameterValue(SunAndMoonAtmosphereDirectionalVector, Value);
			SunDirection = FVector(Value.R, Value.G, Value.B);
		}
	}
	SkyAtmosphereComponent->SetOverrideAtmosphereLightDirection(0, SunDirection);
}

#if WITH_EDITOR
void AFortTimeOfDayManagerAtmosphere::UpdateLightingForEditor()
{
	const FDayPhaseInfo& Settings = GetLightAndFogPhaseSettings(CurrentTimeOfDayEditing);
	PositionTheSunAndMoonModels(GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing));
	UpdateSkyMaterialsForTimeOfDay(CurrentTimeOfDayEditing, CurrentTimeOfDayEditing, 0.0f);
	UpdateHeightFog(Settings.ExpHeightFogValues);
	UpdateDirectionalLight(Settings.DirectionalLightValues, true, 0.0f);
	UpdateSkyLight(Settings.SkyLightValues, true);
	UpdateThreatClouds(Settings.ThreatCloudValues);
	UpdateElementalCharValues(Settings.ElementalCharValues);
	UpdatePostProcessVolumesV2(static_cast<EFortTODMPostProcess::Type>(CurrentTimeOfDayEditing));
	UpdateGlobalMaterialParameters();
	UpdateSkyAtmosphere(GetLightAndFogPhaseSettings(CurrentTimeOfDayEditing).SkyAtmosphereValues);
	GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing);
	UpdateSkyAtmosphereSunDirection();
}
#endif

void AFortTimeOfDayManagerAtmosphere::UpdateLightingForTimeOfDay(float DeltaSeconds)
{
	Super::UpdateLightingForTimeOfDay(DeltaSeconds);

	if (TransitionFromPhase == TransitionToPhase)
	{
		UpdateSkyAtmosphere(GetLightAndFogPhaseSettings(TransitionFromPhase).SkyAtmosphereValues);
	}
	else
	{
		UpdateSkyAtmosphereForTimeOfDay(GetLightAndFogPhaseSettings(TransitionFromPhase).SkyAtmosphereValues, GetLightAndFogPhaseSettings(TransitionToPhase).SkyAtmosphereValues, TransitionBlendPercent);
	}
	UpdateSkyAtmosphereSunDirection();
}
