// Copyright Epic Games, Inc. All Rights Reserved.

#include "EnvironmentLightingActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"

AEnvironmentLightingActor::AEnvironmentLightingActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SkyAtmosphereComponent = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("SkyAtmosphereComponent"));
	if (SkyAtmosphereComponent)
	{
		SkyAtmosphereComponent->SetupAttachment(RootComponent);
	}

	SkyLightComponent = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLightComponent"));
	if (SkyLightComponent)
	{
		SkyLightComponent->SetupAttachment(RootComponent);
	}

	SunRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SunRootComponent"));
	if (SunRootComponent)
	{
		SunRootComponent->SetupAttachment(RootComponent);
	}

	SunComponent = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("SunComponent"));
	if (SunComponent)
	{
		SunComponent->SetupAttachment(SunRootComponent ? SunRootComponent.Get() : RootComponent.Get());
	}

	ExponentialHeightFogComponent = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("ExponentialHeightFogComponent"));
	if (ExponentialHeightFogComponent)
	{
		ExponentialHeightFogComponent->SetupAttachment(RootComponent);
	}

	VolumetricCloudComponent = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("VolumetricCloudComponent"));
	if (VolumetricCloudComponent)
	{
		VolumetricCloudComponent->SetupAttachment(RootComponent);
	}
}
