// Copyright Epic Games, Inc. All Rights Reserved.

#include "Building/BuildingTimeOfDayLights.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effects/FortFXManager.h"
#include "FortKismetLibrary.h"
#include "FortTimeOfDayManagerInterface.h"
#include "HAL/IConsoleManager.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/MaterialInstanceDynamic.h"

static bool bUseNativeLightAnimation = true;
static FAutoConsoleVariableRef CVarUseNativeLightAnimation(
	TEXT("BuildingTimeOfDayLights.UseNativeLightAnimation"),
	bUseNativeLightAnimation,
	TEXT("Do time-of-day light animation in code."),
	ECVF_Default);

#if WITH_EDITOR
static const FString BuildingTimeOfDayLightsActorClassDataVersionKey(TEXT("BuildingTimeOfDayLightsActorClassData"));
static int32 BuildingTimeOfDayLightsActorClassDataVersion = 1;
#endif

void ABuildingTimeOfDayLights::AnimateLightParameters(const TArray<FTimeOfDayControlledLightData>& LightData, const FNativeDayPhaseFloats& LightIntensityByTimeOfDay, const float DayPhaseTransitionLength)
{
	if (UWorld* World = GetWorld())
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(World);
		if (TimeOfDayManager)
		{
			float StartIntensity = 0.0f;
			switch (TimeOfDayManager->GetPreviousDayPhase())
			{
			case EFortDayPhase::Morning:
				StartIntensity = LightIntensityByTimeOfDay.Morning;
				break;
			case EFortDayPhase::Day:
				StartIntensity = LightIntensityByTimeOfDay.Day;
				break;
			case EFortDayPhase::Evening:
				StartIntensity = LightIntensityByTimeOfDay.Evening;
				break;
			case EFortDayPhase::Night:
				StartIntensity = LightIntensityByTimeOfDay.Night;
				break;
			default:
				break;
			}

			float EndIntensity = 0.0f;
			switch (TimeOfDayManager->GetCurrentDayPhase())
			{
			case EFortDayPhase::Morning:
				EndIntensity = LightIntensityByTimeOfDay.Morning;
				break;
			case EFortDayPhase::Day:
				EndIntensity = LightIntensityByTimeOfDay.Day;
				break;
			case EFortDayPhase::Evening:
				EndIntensity = LightIntensityByTimeOfDay.Evening;
				break;
			case EFortDayPhase::Night:
				EndIntensity = LightIntensityByTimeOfDay.Night;
				break;
			default:
				break;
			}

			for (const FTimeOfDayControlledLightData& ControlledLightData : LightData)
			{
				if (ControlledLightData.LightComponent)
				{
					AFortFXManager::AddLightAnimationIntensity(this, ControlledLightData.LightComponent, StartIntensity, EndIntensity, nullptr, false, DayPhaseTransitionLength, false);
				}
			}
		}
	}
}

void ABuildingTimeOfDayLights::AnimateMidValuesForLightsFourLayer(const FNativeDayPhaseFloats& EmissiveIntensityByTimeOfDay, const float DayPhaseTransitionLength)
{
	const float StartValue = FindScalarValueAcrossTimeOfDayPhaseFloats(EmissiveIntensityByTimeOfDay, 0.0f);
	const float EndValue = FindScalarValueAcrossTimeOfDayPhaseFloats(EmissiveIntensityByTimeOfDay, 1.0f);

	if (UStaticMeshComponent* MeshComponent = GetBuildingMeshComponent())
	{
		for (int32 MaterialIndex = 0; MaterialIndex < MeshComponent->GetNumMaterials(); ++MaterialIndex)
		{
			if (UMaterialInstanceDynamic* MID = GetOrCreateMIDOnDefaultMesh(MaterialIndex))
			{
				UMaterial* BaseMaterial = MID->GetBaseMaterial();
				MeshComponent->SetMaterial(MaterialIndex, MID);

				if (static_cast<const FBuildingTimeOfDayLightsActorClassData*>(GetClass()->GetSparseClassData(EGetSparseClassDataMethod::ArchetypeIfNull))->FourLayerMaterial == BaseMaterial)
				{
					HandleBaseSimpleFourLayerMaterials(DayPhaseTransitionLength, StartValue, EndValue);
				}
			}
		}
	}
}

void ABuildingTimeOfDayLights::BeginPlay()
{
	if (GetNetMode() != NM_DedicatedServer && TimeOfDayControlledLightDataArray.Num() > 0)
	{
		FTimeOfDayBlueprintDefaultVariables DefaultVariables;
		DefaultVariables.AlternateShadowStaticMesh = nullptr;
		DefaultVariables.VolumetricLightScatteringIntensity = 0.0f;
		DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues = false;
		DefaultVariables.bDisableStaticMeshShadowCastingWhenLightsAreActive = false;
		DefaultVariables.bUseAnAlternateShadowMeshWhenTheLightIsOff = false;
		DefaultVariables.bCastVolumetricShadows = false;
		GetTimeOfDayBlueprintDefaultVariables(DefaultVariables);

		for (FTimeOfDayControlledLightData& ControlledLightData : TimeOfDayControlledLightDataArray)
		{
			if (ControlledLightData.LightComponent)
			{
				ControlledLightData.LightComponent->SetAffectTranslucentLighting(false);

				if (ControlledLightData.LightComponent)
				{
					ControlledLightData.Position = ControlledLightData.LightComponent->GetComponentLocation();
					ControlledLightData.InitialIntensity = ControlledLightData.LightComponent->Intensity;
				}

				if (ULightComponent* LightComponent = ControlledLightData.LightComponent)
				{
					LightComponent->SetVisibility(!DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues, true);
					LightComponent->SetVolumetricScatteringIntensity(FMath::IsNearlyZero(DefaultVariables.VolumetricLightScatteringIntensity) ? 0.0f : 1.0f);
					LightComponent->SetCastVolumetricShadow(DefaultVariables.bCastVolumetricShadows);
				}

				if (DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues)
				{
					ControlledLightData.LightComponent->SetVisibility(false, true);
				}
			}
		}

		if (DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues)
		{
			if (UStaticMeshComponent* MeshComponent = GetBuildingMeshComponent())
			{
				static const FName EmissiveMultiplierName(TEXT("Emissive Multiplier"));
				static const FName LightConeOpacityName(TEXT("Light Cone Opacity"));

				const int32 NumMaterials = MeshComponent->GetNumMaterials();
				for (int32 MaterialIndex = 0; MaterialIndex < NumMaterials; ++MaterialIndex)
				{
					FLinearColor EmissiveMultiplier = FLinearColor::Black;
					UMaterialInterface* Material = MeshComponent->GetMaterial(MaterialIndex);
					if (Material == nullptr
						|| !Material->IsA(UMaterialInstanceConstant::StaticClass())
						|| (Material->GetVectorParameterValue(FHashedMaterialParameterInfo(EmissiveMultiplierName), EmissiveMultiplier), !EmissiveMultiplier.IsAlmostBlack()))
					{
						if (UMaterialInstanceDynamic* MID = GetOrCreateMIDOnDefaultMesh(MaterialIndex))
						{
							MID->SetVectorParameterValue(EmissiveMultiplierName, FLinearColor::Black);
							MID->SetScalarParameterValue(LightConeOpacityName, 0.0f);
						}
					}
				}
			}
		}
	}

	Super::BeginPlay();
}

void ABuildingTimeOfDayLights::DoDayPhaseChangedLightAnimation(const bool bIsAtCreation, TArray<FLinearColor>& EmissiveMultipliers, TArray<float>& LightConeOpacities, const TArray<FTimeOfDayControlledLightData>& LightData, const FNativeDayPhaseFloats& LightIntensityByTimeOfDay, const float DayPhaseTransitionLength, const FNativeDayPhaseFloats& EmissiveIntensityByTimeOfDay)
{
	if (bIsAtCreation)
	{
		InitializeLightValuesAndStoreMaterials(EmissiveMultipliers, LightConeOpacities, LightData, LightIntensityByTimeOfDay, DayPhaseTransitionLength, EmissiveIntensityByTimeOfDay);
	}
	else
	{
		AnimateLightParameters(LightData, LightIntensityByTimeOfDay, DayPhaseTransitionLength);
		SetMidValuesForLights(EmissiveIntensityByTimeOfDay, LightConeOpacities, DayPhaseTransitionLength, EmissiveMultipliers);
	}

	AnimateMidValuesForLightsFourLayer(EmissiveIntensityByTimeOfDay, DayPhaseTransitionLength);
}

float ABuildingTimeOfDayLights::FindScalarValueAcrossTimeOfDayPhaseFloats(const FNativeDayPhaseFloats& DayPhaseFloats, const float Alpha)
{
	if (UWorld* World = GetWorld())
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(World);
		if (TimeOfDayManager)
		{
			float PreviousValue = 0.0f;
			switch (TimeOfDayManager->GetPreviousDayPhase())
			{
			case EFortDayPhase::Morning:
				PreviousValue = DayPhaseFloats.Morning;
				break;
			case EFortDayPhase::Day:
				PreviousValue = DayPhaseFloats.Day;
				break;
			case EFortDayPhase::Evening:
				PreviousValue = DayPhaseFloats.Evening;
				break;
			case EFortDayPhase::Night:
				PreviousValue = DayPhaseFloats.Night;
				break;
			default:
				break;
			}

			float CurrentValue = 0.0f;
			switch (TimeOfDayManager->GetCurrentDayPhase())
			{
			case EFortDayPhase::Morning:
				CurrentValue = DayPhaseFloats.Morning;
				break;
			case EFortDayPhase::Day:
				CurrentValue = DayPhaseFloats.Day;
				break;
			case EFortDayPhase::Evening:
				CurrentValue = DayPhaseFloats.Evening;
				break;
			case EFortDayPhase::Night:
				CurrentValue = DayPhaseFloats.Night;
				break;
			default:
				break;
			}

			return FMath::Lerp(PreviousValue, CurrentValue, Alpha);
		}
	}

	return 0.0f;
}

void ABuildingTimeOfDayLights::GetTimeOfDayBlueprintDefaultVariables_Implementation(FTimeOfDayBlueprintDefaultVariables& OutVariables)
{
}

void ABuildingTimeOfDayLights::HandleBaseSimpleFourLayerMaterials(const float Duration, const float Start, const float End)
{
	for (const FNativeBuildingPropFourLayerMaterial& FourLayerMaterial : FourLayerColorInfo)
	{
		for (const TPair<FName, FLinearColor>& EmissiveColor : FourLayerMaterial.EmissiveColors)
		{
			const FLinearColor EndValue(EmissiveColor.Value.R, EmissiveColor.Value.G, EmissiveColor.Value.B, End);
			const FLinearColor StartValue(EmissiveColor.Value.R, EmissiveColor.Value.G, EmissiveColor.Value.B, Start);
			AFortFXManager::AddMIDAnimationColor(this, FourLayerMaterial.MID, EmissiveColor.Key, StartValue, EndValue, nullptr, false, Duration, false);
		}
	}
}

void ABuildingTimeOfDayLights::InitializeLightValuesAndStoreMaterials(TArray<FLinearColor>& EmissiveMultipliers, TArray<float>& LightConeOpacities, const TArray<FTimeOfDayControlledLightData>& LightData, const FNativeDayPhaseFloats& LightIntensityByTimeOfDay, const float DayPhaseTransitionLength, const FNativeDayPhaseFloats& EmissiveIntensityByTimeOfDay)
{
	static const FName EmissiveMultiplierName(TEXT("Emissive Multiplier"));
	static const FName LightConeOpacityName(TEXT("Light Cone Opacity"));

	if (EmissiveMultipliers.Num() == 0)
	{
		if (UStaticMeshComponent* MeshComponent = GetBuildingMeshComponent())
		{
			for (int32 MaterialIndex = 0; MaterialIndex < MeshComponent->GetNumMaterials(); ++MaterialIndex)
			{
				if (UMaterialInstanceDynamic* MID = GetOrCreateMIDOnDefaultMesh(MaterialIndex))
				{
					FLinearColor EmissiveMultiplier;
					MID->GetVectorParameterValue(FHashedMaterialParameterInfo(EmissiveMultiplierName), EmissiveMultiplier);
					EmissiveMultipliers.Add(EmissiveMultiplier);

					float LightConeOpacity;
					MID->GetScalarParameterValue(FHashedMaterialParameterInfo(LightConeOpacityName), LightConeOpacity);
					LightConeOpacities.Add(LightConeOpacity);
				}
			}
		}
	}

	for (const FTimeOfDayControlledLightData& ControlledLightData : LightData)
	{
		if (ControlledLightData.LightComponent)
		{
			SetLightIntensityByDayPhase(ControlledLightData.LightComponent, LightIntensityByTimeOfDay);
		}
	}

	SetMidValuesForLights(EmissiveIntensityByTimeOfDay, LightConeOpacities, DayPhaseTransitionLength, EmissiveMultipliers);

	const float EmissiveIntensity = FindScalarValueAcrossTimeOfDayPhaseFloats(EmissiveIntensityByTimeOfDay, 1.0f);

	if (UStaticMeshComponent* MeshComponent = GetBuildingMeshComponent())
	{
		for (int32 MaterialIndex = 0; MaterialIndex < MeshComponent->GetNumMaterials(); ++MaterialIndex)
		{
			if (UMaterialInstanceDynamic* MID = GetOrCreateMIDOnDefaultMesh(MaterialIndex))
			{
				if (MaterialIndex < LightConeOpacities.Num())
				{
					MID->SetScalarParameterValue(LightConeOpacityName, EmissiveIntensity * LightConeOpacities[MaterialIndex]);
				}

				if (MaterialIndex < EmissiveMultipliers.Num())
				{
					MID->SetVectorParameterValue(EmissiveMultiplierName, EmissiveMultipliers[MaterialIndex] * EmissiveIntensity);
				}
			}
		}
	}
}

#if WITH_EDITOR
void ABuildingTimeOfDayLights::MoveDataToSparseClassData(bool bCopyFromSparseClassData)
{
	if (FBuildingTimeOfDayLightsActorClassData* SparseClassData = static_cast<FBuildingTimeOfDayLightsActorClassData*>(GetClass()->GetOrCreateSparseClassData()))
	{
		TMap<FString, FFortSparseClassDataVersionEntry>& ClassToProcessedVersionMap = SparseClassData->VersionData.ClassToProcessedVersionMap;

		const FFortSparseClassDataVersionEntry* ProcessedVersion = nullptr;
		if (!bCopyFromSparseClassData)
		{
			ProcessedVersion = ClassToProcessedVersionMap.Find(BuildingTimeOfDayLightsActorClassDataVersionKey);
		}

		if (bCopyFromSparseClassData || (ProcessedVersion != nullptr && ProcessedVersion->Version >= 1))
		{
			FourLayerMaterial_DEPRECATED = SparseClassData->FourLayerMaterial;
		}
		else
		{
			SparseClassData->FourLayerMaterial = FourLayerMaterial_DEPRECATED;
		}

		ClassToProcessedVersionMap.FindOrAdd(BuildingTimeOfDayLightsActorClassDataVersionKey).Version = BuildingTimeOfDayLightsActorClassDataVersion;
	}
}
#endif

void ABuildingTimeOfDayLights::OnConstruction(const FTransform& Transform)
{
	if (GetNetMode() != NM_DedicatedServer)
	{
		TArray<ULightComponent*> LightComponents;
		GetComponents<ULightComponent>(LightComponents);
		LightComponents.Sort([](const ULightComponent& A, const ULightComponent& B)
		{
			return A.GetName().Compare(B.GetName(), ESearchCase::CaseSensitive) < 0;
		});

		TimeOfDayControlledLightDataArray.Empty(LightComponents.Num());

		for (ULightComponent* LightComponent : LightComponents)
		{
			if (LightComponent && !LightComponent->ComponentTags.Contains("IgnoreTimeOfDay"))
			{
				FTimeOfDayControlledLightData& ControlledLightData = TimeOfDayControlledLightDataArray.AddDefaulted_GetRef();
				ControlledLightData.LightComponent = LightComponent;
				ControlledLightData.Position = LightComponent->GetComponentLocation();
				ControlledLightData.InitialIntensity = LightComponent->Intensity;
			}
		}

		if (TimeOfDayControlledLightDataArray.Num() > 0)
		{
			FTimeOfDayBlueprintDefaultVariables DefaultVariables;
			DefaultVariables.AlternateShadowStaticMesh = nullptr;
			DefaultVariables.VolumetricLightScatteringIntensity = 0.0f;
			DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues = false;
			DefaultVariables.bDisableStaticMeshShadowCastingWhenLightsAreActive = false;
			DefaultVariables.bUseAnAlternateShadowMeshWhenTheLightIsOff = false;
			DefaultVariables.bCastVolumetricShadows = false;
			GetTimeOfDayBlueprintDefaultVariables(DefaultVariables);

			if (UStaticMeshComponent* MeshComponent = GetBuildingMeshComponent())
			{
				MeshComponent->SetCastShadow(DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues || !DefaultVariables.bDisableStaticMeshShadowCastingWhenLightsAreActive);
			}

			for (FTimeOfDayControlledLightData& ControlledLightData : TimeOfDayControlledLightDataArray)
			{
				if (ULightComponent* LightComponent = ControlledLightData.LightComponent)
				{
					LightComponent->SetVisibility(!DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues, true);
					LightComponent->SetVolumetricScatteringIntensity(DefaultVariables.VolumetricLightScatteringIntensity);
					LightComponent->SetCastVolumetricShadow(false);
				}
			}

			if (DefaultVariables.AlternateShadowStaticMesh && !DefaultVariables.bDisableTODLightsAndMaterialEmissiveValues && DefaultVariables.bUseAnAlternateShadowMeshWhenTheLightIsOff)
			{
				SetStaticMesh(DefaultVariables.AlternateShadowStaticMesh);
			}
		}
	}

	Super::OnConstruction(Transform);
}

void ABuildingTimeOfDayLights::SetLightIntensityByDayPhase(ULightComponent* LightComponent, const FNativeDayPhaseFloats& LightIntensityByTimeOfDay)
{
	if (LightComponent)
	{
		if (UWorld* World = GetWorld())
		{
			TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(World);
			if (TimeOfDayManager)
			{
				float Intensity = 1.0f;
				switch (TimeOfDayManager->GetCurrentDayPhase())
				{
				case EFortDayPhase::Morning:
					Intensity = LightIntensityByTimeOfDay.Morning;
					break;
				case EFortDayPhase::Day:
					Intensity = LightIntensityByTimeOfDay.Day;
					break;
				case EFortDayPhase::Evening:
					Intensity = LightIntensityByTimeOfDay.Evening;
					break;
				case EFortDayPhase::Night:
					Intensity = LightIntensityByTimeOfDay.Night;
					break;
				default:
					break;
				}

				LightComponent->SetIntensity(Intensity);
			}
		}
	}
}

void ABuildingTimeOfDayLights::SetMidValuesForLights(const FNativeDayPhaseFloats& EmissiveIntensityByTimeOfDay, const TArray<float>& LightConeOpacities, const float DayPhaseTransitionLength, const TArray<FLinearColor>& EmissiveMultipliers)
{
	const float StartValue = FindScalarValueAcrossTimeOfDayPhaseFloats(EmissiveIntensityByTimeOfDay, 0.0f);
	const float EndValue = FindScalarValueAcrossTimeOfDayPhaseFloats(EmissiveIntensityByTimeOfDay, 1.0f);

	if (UStaticMeshComponent* MeshComponent = GetBuildingMeshComponent())
	{
		for (int32 MaterialIndex = 0; MaterialIndex < MeshComponent->GetNumMaterials(); ++MaterialIndex)
		{
			if (UMaterialInstanceDynamic* MID = GetOrCreateMIDOnDefaultMesh(MaterialIndex))
			{
				UMaterial* BaseMaterial = MID->GetBaseMaterial();
				MeshComponent->SetMaterial(MaterialIndex, MID);

				if (static_cast<const FBuildingTimeOfDayLightsActorClassData*>(GetClass()->GetSparseClassData(EGetSparseClassDataMethod::ArchetypeIfNull))->FourLayerMaterial != BaseMaterial)
				{
					static const FName EmissiveMultiplierName(TEXT("Emissive Multiplier"));
					static const FName LightConeOpacityName(TEXT("Light Cone Opacity"));

					if (MaterialIndex < LightConeOpacities.Num())
					{
						const float LightConeOpacity = LightConeOpacities[MaterialIndex];
						AFortFXManager::AddMIDAnimationFloat(this, MID, LightConeOpacityName, LightConeOpacity * StartValue, LightConeOpacity * EndValue, nullptr, false, DayPhaseTransitionLength, false);
					}

					if (MaterialIndex < EmissiveMultipliers.Num())
					{
						const FLinearColor& EmissiveMultiplier = EmissiveMultipliers[MaterialIndex];
						AFortFXManager::AddMIDAnimationColor(this, MID, EmissiveMultiplierName, EmissiveMultiplier * StartValue, EmissiveMultiplier * EndValue, nullptr, false, DayPhaseTransitionLength, false);
					}
				}
			}
		}
	}
}

bool ABuildingTimeOfDayLights::UseNativeLightAnimation() const
{
	return bUseNativeLightAnimation;
}
