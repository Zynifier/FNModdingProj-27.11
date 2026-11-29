// Copyright Epic Games, Inc. All Rights Reserved.

#include "Components/FortTimeOfDayWeatherComponent.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Components/PostProcessComponent.h"
#include "Curves/CurveFloat.h"
#include "Curves/CurveLinearColor.h"
#include "Curves/CurveVector.h"
#include "DisplayDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "FortniteGame.h"
#include "FortDeterminismConfig.h"
#include "FortGameInstance.h"
#include "FortGameState.h"
#include "FortKismetLibrary.h"
#include "FortTimeOfDayEditorViewSettings.h"
#include "FortTimeOfDayManager.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortWorldSettings.h"
#include "Athena/FortGameStateAthena.h"
#include "Athena/FortPlaylistAthena.h"
#include "Athena/GameStateComponents/FortGameStateComponent_BattleRoyaleGamePhaseLogic.h"
#include "Online/FortSeasonalEventManager.h"

bool FFortTimeOfDayCurve_Float::IsValid() const
{
	return !bUseCurve || Curve != nullptr;
}

float FFortTimeOfDayCurve_Float::GetValue(float InTime, float DefaultValue) const
{
	if (!bUseCurve)
	{
		return FlatValue;
	}

	if (Curve == nullptr)
	{
		return DefaultValue;
	}

	return Curve->GetFloatValue(InTime);
}

bool FFortTimeOfDayCurve_LinearColor::IsValid() const
{
	return !bUseCurve || Curve != nullptr;
}

FLinearColor FFortTimeOfDayCurve_LinearColor::GetValue(float InTime, const FLinearColor& DefaultValue) const
{
	if (!bUseCurve)
	{
		return FlatValue;
	}

	if (Curve == nullptr)
	{
		return DefaultValue;
	}

	return Curve->GetLinearColorValue(InTime);
}

bool FFortTimeOfDayCurve_Vector::IsValid() const
{
	return !bUseCurve || Curve != nullptr;
}

FVector FFortTimeOfDayCurve_Vector::GetValue(float InTime, const FVector& DefaultValue) const
{
	if (!bUseCurve)
	{
		return FlatValue;
	}

	if (Curve == nullptr)
	{
		return DefaultValue;
	}

	return Curve->GetVectorValue(InTime);
}

FGlobalWeatherData::FGlobalWeatherData()
	: EnableChanceMin(1.0f)
	, EnableChanceMax(1.0f)
	, Frequency(nullptr)
	, FrequencyMin(30.0f)
	, FrequencyMax(30.0f)
	, Chance(nullptr)
	, ChanceMin(0.0f)
	, ChanceMax(1.0f)
	, ChanceMultiplierOverElapsedMinutes(nullptr)
	, DurationMin(30.0f)
	, DurationMax(30.0f)
	, CooldownMin(10.0f)
	, CooldownMax(10.0f)
	, ChanceToRemainActiveMin(0.0f)
	, ChanceToRemainActiveMax(0.25f)
	, BlendInMin(1.0f)
	, BlendInMax(1.0f)
	, BlendOutMin(1.0f)
	, BlendOutMax(1.0f)
	, TimeForNextAttempt(-1.0f)
	, bIsEnabled(false)
	, bOverride_PostProcessBlendWeight(false)
{
}

UFortTimeOfDayWeatherComponent::UFortTimeOfDayWeatherComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, CurrentWindStrength(0.0f)
	, WeatherEventStartDelayMin(10.0f)
	, WeatherEventStartDelayMax(10.0f)
	, WeatherEventEndedCooldownMin(10.0f)
	, WeatherEventEndedCooldownMax(10.0f)
	, GamePhaseToStart(EAthenaGamePhase::SafeZones)
	, bWeatherDisabled(false)
	, bWeatherEventsDisabledByCheat(false)
	, bWeatherStarted(false)
	, WeatherState(EGlobalWeatherState::Inactive)
	, WeatherStartTime(FLT_MAX)
	, WeatherEventAttemptStart(FLT_MAX)
	, LocalWeatherEventIndex(INDEX_NONE)
	, CurrentBlendTime(-1.0f)
	, TargetBlendTime(-1.0f)
	, BlendTimeLength(-1.0f)
	, PostProcessComponent(nullptr)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bAllowTickOnDedicatedServer = true;
	SetIsReplicatedByDefault(true);
	bAutoRegister = true;
	bAutoActivate = true;
}

void UFortTimeOfDayWeatherComponent::OnShowDebugInfo(AHUD* HUD, UCanvas* Canvas, const FDebugDisplayInfo& DisplayInfo, float& YL, float& YPos)
{
	static const FName NAME_Weather("Weather");

	if (Canvas && HUD && GetOwnerRole() == ROLE_SimulatedProxy && HUD->ShouldDisplayDebug(NAME_Weather) && !bWeatherDisabled && !bWeatherEventsDisabledByCheat)
	{
		AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner());
		if (ensure(TimeOfDayManager != nullptr))
		{
			FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;
			DisplayDebugManager.SetFont(GEngine->GetSmallFont());
			DisplayDebugManager.SetDrawColor(FColor::Green);

			DisplayDebugManager.DrawString(FString::Printf(TEXT("Current Time of Day : %s"), *TimeOfDayManager->GetTimeOfDayAsString()));
			DisplayDebugManager.DrawString(FString::Printf(TEXT("Weather - %d events available"), GlobalWeatherDataArray.Num()));

			if (GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex))
			{
				switch (WeatherState)
				{
				case EGlobalWeatherState::Active:
					DisplayDebugManager.SetDrawColor(FColor::Green);
					break;
				case EGlobalWeatherState::BlendingIn:
					DisplayDebugManager.SetDrawColor(FColor::Yellow);
					break;
				case EGlobalWeatherState::BlendingOut:
					DisplayDebugManager.SetDrawColor(FColor::Red);
					break;
				default:
					break;
				}

				const FGlobalWeatherData& CurrentWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex];
				DisplayDebugManager.DrawString(FString::Printf(TEXT("Current Event Index : %d"), LocalWeatherEventIndex));
				DisplayDebugManager.DrawString(FString::Printf(TEXT("Current Event Name : %s"), *CurrentWeatherData.WeatherEventName));
				DisplayDebugManager.DrawString(FString::Printf(TEXT("Current Event Tags : %s"), *CurrentWeatherData.WeatherEventTags.ToStringSimple()));
				DisplayDebugManager.DrawString(FString::Printf(TEXT("Blend Percent : %f"), GetBlendTimePercentage()));
			}
		}
	}
}

void UFortTimeOfDayWeatherComponent::BeginPlay()
{
	Super::BeginPlay();

	AHUD::OnShowDebugInfo.AddUObject(this, &ThisClass::OnShowDebugInfo);

	UWorld* World = GetWorld();
	if (ensure(World != nullptr))
	{
		bWeatherDisabled = DisableWeather.AsBool();
		bWeatherDisabled |= UFortDeterminismConfig::IsUsingWeatherDeterminism();

		if (AFortWorldSettings* WorldSettings = Cast<AFortWorldSettings>(World->GetWorldSettings()))
		{
			bWeatherDisabled |= WorldSettings->bDisableGlobalWeatherEvents;
		}

		if (AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner()))
		{
			TimeOfDayManager->SetWeatherComponent(this);
			bWeatherDisabled |= TimeOfDayManager->DisableGlobalWeatherEvents;

			if (AFortGameState* FortGameState = World->GetGameState<AFortGameState>())
			{
				TScriptInterface<IFortTimeOfDayManagerInterface> GameStateTimeOfDayManager = FortGameState->GetTimeOfDayManager();
				if (GameStateTimeOfDayManager)
				{
					HandleTimeOfDayManagerChanged(GameStateTimeOfDayManager, FortGameState);
				}
				else
				{
					FortGameState->OnTimeOfDayManagerChanged.AddUObject(this, &ThisClass::HandleTimeOfDayManagerChanged, FortGameState);
				}
			}
		}

		if (GetOwnerRole() == ROLE_Authority)
		{
			for (FGlobalWeatherData& WeatherData : GlobalWeatherDataArray)
			{
				const float EnableChance = FMath::FRandRange(WeatherData.EnableChanceMin.GetValue(), WeatherData.EnableChanceMax.GetValue());
				const float EnableRoll = FMath::FRand();
				WeatherData.bIsEnabled = EnableChance > 0.0f && EnableRoll <= EnableChance;
			}

			AFortGameStateAthena* GameStateAthena = Cast<AFortGameStateAthena>(World->GetGameState());
			if (GameStateAthena)
			{
				SetupForGameState(GameStateAthena);
			}
			else
			{
				World->GameStateSetEvent.AddUObject(this, &ThisClass::OnGameStateSet);
			}
		}
	}
}

void UFortTimeOfDayWeatherComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bWeatherDisabled)
	{
		SetIsReplicated(false);
		SetComponentTickEnabled(false);

		if (AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner()))
		{
			TimeOfDayManager->SetWeatherComponent(nullptr);
		}
	}
	else if (GetOwnerRole() == ROLE_Authority)
	{
		AttemptStartWeatherEvent();
		AttemptEndWeatherEvent();
	}
	else
	{
		UpdateWeatherStateForBlending(DeltaTime);
		UpdateWind();
		UpdatePostProcess();
	}
}

void UFortTimeOfDayWeatherComponent::OnRegister()
{
	Super::OnRegister();

	if (!IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		if (PostProcessComponent == nullptr)
		{
			if (AActor* Owner = GetOwner())
			{
				PostProcessComponent = NewObject<UPostProcessComponent>(Owner);
				Owner->AddOwnedComponent(PostProcessComponent);
				PostProcessComponent->SetupAttachment(Owner->GetRootComponent());
				PostProcessComponent->RegisterComponent();
				PostProcessComponent->Priority = -0.5f;
				PostProcessComponent->bUnbound = true;
				PostProcessComponent->bEnabled = false;
				PostProcessComponent->BlendWeight = 0.0f;
			}
		}

		for (FGlobalWeatherData& WeatherData : GlobalWeatherDataArray)
		{
			if (WeatherData.MaterialWeatherData.SkyMaterialInstance)
			{
				WeatherData.MaterialWeatherData.DynamicSkyMaterialInstance = UMaterialInstanceDynamic::Create(WeatherData.MaterialWeatherData.SkyMaterialInstance, this);
			}
		}
	}
}

void UFortTimeOfDayWeatherComponent::OnUnregister()
{
	Super::OnUnregister();

	if (PostProcessComponent)
	{
		PostProcessComponent->SetVisibility(false);
		PostProcessComponent->bEnabled = false;
		PostProcessComponent->DestroyComponent();
		PostProcessComponent = nullptr;
	}
}

void UFortTimeOfDayWeatherComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UFortTimeOfDayWeatherComponent, WeatherEventData, Params);
}

void UFortTimeOfDayWeatherComponent::ActivateWeather()
{
	if (!bWeatherDisabled)
	{
		WeatherEventAttemptStart = UFortKismetLibrary::GetServerWorldTimeSeconds(GetWorld()) + FMath::FRandRange(WeatherEventStartDelayMin.GetValue(), WeatherEventStartDelayMax.GetValue());
		SetComponentTickEnabled(true);
	}
}

void UFortTimeOfDayWeatherComponent::AttemptStartWeatherEvent()
{
	if (GetOwnerRole() != ROLE_Authority || bWeatherDisabled || bWeatherEventsDisabledByCheat || WeatherState != EGlobalWeatherState::Inactive)
	{
		return;
	}

	UWorld* World = GetWorld();
	const float CurrentTime = UFortKismetLibrary::GetServerWorldTimeSeconds(World);

	if (!bWeatherStarted)
	{
		bool bCanStartWeather = true;
		if (GamePhaseToStart != EAthenaGamePhase::None)
		{
			if (CachedGameState.IsValid())
			{
				const UFortGameStateComponent_BattleRoyaleGamePhaseLogic* GamePhaseLogic = UFortGameStateComponent_BattleRoyaleGamePhaseLogic::Get(World);
				const EAthenaGamePhase CurrentGamePhase = GamePhaseLogic ? GamePhaseLogic->GetGamePhase() : EAthenaGamePhase::None;
				if (CurrentGamePhase < GamePhaseToStart)
				{
					return;
				}
			}
			else
			{
				bCanStartWeather = false;
			}
		}

		if (bCanStartWeather)
		{
			WeatherStartTime = CurrentTime;
			bWeatherStarted = true;
		}
	}

	if (CurrentTime >= WeatherEventAttemptStart)
	{
		AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner());
		if (ensure(TimeOfDayManager != nullptr))
		{
			const float TimeOfDay = TimeOfDayManager->GetTimeOfDay();

			for (int32 WeatherEventIndex = 0; WeatherEventIndex < GlobalWeatherDataArray.Num(); ++WeatherEventIndex)
			{
				FGlobalWeatherData& WeatherData = GlobalWeatherDataArray[WeatherEventIndex];
				if (!WeatherData.bIsEnabled)
				{
					continue;
				}

				if (WeatherData.TimeForNextAttempt >= 0.0f && CurrentTime < WeatherData.TimeForNextAttempt)
				{
					continue;
				}

				if (!WeatherData.RequiredCalendarEvent.IsEmpty() && World)
				{
					UFortGameInstance* GameInstance = World->GetGameInstance<UFortGameInstance>();
					UFortSeasonalEventManager* EventManager = GameInstance ? GameInstance->GetEventManager() : nullptr;
					if (EventManager && !EventManager->IsEventFlagActive(WeatherData.RequiredCalendarEvent))
					{
						continue;
					}
				}

				const float AttemptFrequency = WeatherData.Frequency ? WeatherData.Frequency->GetFloatValue(TimeOfDay) : FMath::FRandRange(WeatherData.FrequencyMin.GetValue(), WeatherData.FrequencyMax.GetValue());
				WeatherData.TimeForNextAttempt = AttemptFrequency + CurrentTime;

				const float AttemptChance = WeatherData.Chance ? WeatherData.Chance->GetFloatValue(TimeOfDay) : FMath::FRandRange(WeatherData.ChanceMin.GetValue(), WeatherData.ChanceMax.GetValue());
				const float ElapsedMinutes = FMath::Max(CurrentTime - WeatherStartTime, 0.0f) / 60.0f;
				const float ChanceMultiplier = WeatherData.ChanceMultiplierOverElapsedMinutes ? WeatherData.ChanceMultiplierOverElapsedMinutes->GetFloatValue(ElapsedMinutes) : 1.0f;
				const float FinalChance = ChanceMultiplier * AttemptChance;
				const float ChanceRoll = FMath::FRand();
				if (FinalChance > 0.0f && ChanceRoll <= FinalChance)
				{
					WeatherEventData.StartTime = CurrentTime;
					WeatherState = EGlobalWeatherState::Active;
					LocalWeatherEventIndex = WeatherEventIndex;
					WeatherEventData.Index = WeatherEventIndex;
					WeatherEventData.EndTime = FMath::FRandRange(WeatherData.DurationMin.GetValue(), WeatherData.DurationMax.GetValue()) + CurrentTime;
					WeatherEventData.BlendInDuration = FMath::FRandRange(WeatherData.BlendInMin.GetValue(), WeatherData.BlendInMax.GetValue());
					WeatherEventData.BlendOutDuration = FMath::FRandRange(WeatherData.BlendOutMin.GetValue(), WeatherData.BlendOutMax.GetValue());
					MARK_PROPERTY_DIRTY_FROM_NAME(UFortTimeOfDayWeatherComponent, WeatherEventData, this);

					if (AActor* Owner = GetOwner())
					{
						Owner->FlushNetDormancy();
					}
					break;
				}
			}

			if (LocalWeatherEventIndex != INDEX_NONE)
			{
				const FGlobalWeatherData& CurrentWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex];
				UE_LOG(LogFortDayNight, VeryVerbose, TEXT("AttemptStartWeatherEvent - Picked Weather Event [%s]"), *CurrentWeatherData.WeatherEventName);

				OnWeatherStateChanged.Broadcast(WeatherState);
				OnWeatherChanged.Broadcast(WeatherState, WeatherEventData);
			}
		}
	}
}

void UFortTimeOfDayWeatherComponent::AttemptEndWeatherEvent()
{
	if (GetOwnerRole() == ROLE_Authority && WeatherState != EGlobalWeatherState::Inactive)
	{
		const float CurrentTime = UFortKismetLibrary::GetServerWorldTimeSeconds(GetWorld());
		if (CurrentTime >= WeatherEventData.EndTime)
		{
			AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner());
			if (ensure(TimeOfDayManager != nullptr))
			{
				FGlobalWeatherData& CurrentWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex];
				UE_LOG(LogFortDayNight, VeryVerbose, TEXT("AttemptEndWeatherEvent - Ending Weather Event [%s]"), *CurrentWeatherData.WeatherEventName);

				const float ChanceToRemainActive = FMath::FRandRange(CurrentWeatherData.ChanceToRemainActiveMin.GetValue(), CurrentWeatherData.ChanceToRemainActiveMax.GetValue());
				const float RemainActiveRoll = FMath::FRand();
				if (ChanceToRemainActive > 0.0f && RemainActiveRoll <= ChanceToRemainActive)
				{
					WeatherEventData.EndTime = FMath::FRandRange(CurrentWeatherData.DurationMin.GetValue(), CurrentWeatherData.DurationMax.GetValue()) + CurrentTime;
					MARK_PROPERTY_DIRTY_FROM_NAME(UFortTimeOfDayWeatherComponent, WeatherEventData, this);

					if (AActor* Owner = GetOwner())
					{
						Owner->FlushNetDormancy();
					}
				}
				else
				{
					CurrentWeatherData.TimeForNextAttempt = FMath::FRandRange(CurrentWeatherData.CooldownMin.GetValue(), CurrentWeatherData.CooldownMax.GetValue()) + CurrentTime;
					WeatherState = EGlobalWeatherState::Inactive;
					LocalWeatherEventIndex = INDEX_NONE;
					WeatherEventData.Index = INDEX_NONE;
					MARK_PROPERTY_DIRTY_FROM_NAME(UFortTimeOfDayWeatherComponent, WeatherEventData, this);

					if (AActor* Owner = GetOwner())
					{
						Owner->FlushNetDormancy();
					}

					WeatherEventAttemptStart = CurrentTime + FMath::FRandRange(WeatherEventEndedCooldownMin.GetValue(), WeatherEventEndedCooldownMax.GetValue()) + CurrentWeatherData.BlendOutMax.GetValue() * 1.25f;

					OnWeatherStateChanged.Broadcast(WeatherState);
					OnWeatherChanged.Broadcast(WeatherState, WeatherEventData);
				}
			}
		}
	}
}

void UFortTimeOfDayWeatherComponent::SetupWeatherStateForBlending()
{
	const float CurrentTime = UFortKismetLibrary::GetServerWorldTimeSeconds(GetWorld());

	if (WeatherState == EGlobalWeatherState::BlendingIn)
	{
		BlendTimeLength = WeatherEventData.BlendInDuration;
		CurrentBlendTime = FMath::Clamp(CurrentTime - WeatherEventData.StartTime, 0.0f, BlendTimeLength);
		TargetBlendTime = BlendTimeLength;
		UE_LOG(LogFortDayNight, VeryVerbose, TEXT("SetupWeatherStateForBlending - Blending In; Length[%f]"), BlendTimeLength);
	}
	else if (WeatherState == EGlobalWeatherState::BlendingOut)
	{
		const float BlendPercentage = FMath::IsNearlyEqual(WeatherEventData.StartTime, WeatherEventData.EndTime) ? 0.0f : GetBlendTimePercentage();
		BlendTimeLength = WeatherEventData.BlendOutDuration;
		CurrentBlendTime = FMath::Clamp(BlendTimeLength * BlendPercentage - FMath::Max(CurrentTime - WeatherEventData.EndTime, 0.0f), 0.0f, BlendTimeLength);
		TargetBlendTime = 0.0f;
		UE_LOG(LogFortDayNight, VeryVerbose, TEXT("SetupWeatherStateForBlending - Blending Out; Length[%f]"), BlendTimeLength);
	}

	if (UMaterialParameterCollectionInstance* ParameterCollectionInstance = GetMaterialParameterCollectionInstance())
	{
		static const FName NAME_CurrentWeatherEventIntensity(TEXT("CurrentWeatherEventIntensity"));
		ParameterCollectionInstance->SetScalarParameterValue(NAME_CurrentWeatherEventIntensity, GetBlendTimePercentage());
	}
}

void UFortTimeOfDayWeatherComponent::UpdateWeatherStateForBlending(float DeltaTime)
{
	if (GetOwnerRole() == ROLE_Authority || WeatherState == EGlobalWeatherState::Inactive)
	{
		return;
	}

	if (!GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex))
	{
		WeatherState = EGlobalWeatherState::Inactive;
		OnWeatherStateChanged.Broadcast(WeatherState);
		OnWeatherChanged.Broadcast(WeatherState, WeatherEventData);
		return;
	}

	if (WeatherState != EGlobalWeatherState::BlendingIn && WeatherState != EGlobalWeatherState::BlendingOut)
	{
		return;
	}

	ensure(!FMath::IsNearlyEqual(CurrentBlendTime, -1.0f));
	ensure(!FMath::IsNearlyEqual(TargetBlendTime, -1.0f));
	if (!ensure(BlendTimeLength > 0.0f))
	{
		return;
	}

	const EGlobalWeatherState PreviousWeatherState = WeatherState;
	if (WeatherState == EGlobalWeatherState::BlendingOut)
	{
		DeltaTime = -DeltaTime;
	}

	CurrentBlendTime = FMath::Clamp(CurrentBlendTime + DeltaTime, 0.0f, BlendTimeLength);
	UE_LOG(LogFortDayNight, VeryVerbose, TEXT("UpdateWeatherStateForBlending - Current Blend Time [%f]"), CurrentBlendTime);

	if (WeatherState == EGlobalWeatherState::BlendingIn)
	{
		if (FMath::IsNearlyEqual(CurrentBlendTime, TargetBlendTime))
		{
			WeatherState = EGlobalWeatherState::Active;
		}
	}
	else if (WeatherState == EGlobalWeatherState::BlendingOut && FMath::IsNearlyZero(CurrentBlendTime))
	{
		WeatherState = EGlobalWeatherState::Inactive;
		LocalWeatherEventIndex = INDEX_NONE;
		ResetWind();
		ResetPostProcess();
	}

	if (UMaterialParameterCollectionInstance* ParameterCollectionInstance = GetMaterialParameterCollectionInstance())
	{
		static const FName NAME_CurrentWeatherEventIntensity(TEXT("CurrentWeatherEventIntensity"));
		ParameterCollectionInstance->SetScalarParameterValue(NAME_CurrentWeatherEventIntensity, GetBlendTimePercentage());
	}

	if (PreviousWeatherState != WeatherState)
	{
		OnWeatherStateChanged.Broadcast(WeatherState);
		OnWeatherChanged.Broadcast(WeatherState, WeatherEventData);
	}
}

void UFortTimeOfDayWeatherComponent::ResetWind()
{
	if (GetOwnerRole() != ROLE_Authority)
	{
		CurrentWindDirection = FVector::ZeroVector;
		CurrentWindStrength = 0.0f;

		if (UMaterialParameterCollectionInstance* ParameterCollectionInstance = GetMaterialParameterCollectionInstance())
		{
			static const FName NAME_WeatherWindDirectionAndStrength(TEXT("WeatherWindDirectionAndStrength"));
			ParameterCollectionInstance->SetVectorParameterValue(NAME_WeatherWindDirectionAndStrength, FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
		}
	}
}

void UFortTimeOfDayWeatherComponent::ResetPostProcess()
{
	if (GetOwnerRole() != ROLE_Authority && PostProcessComponent)
	{
		PostProcessComponent->bEnabled = false;
		PostProcessComponent->BlendWeight = 0.0f;
	}
}

void UFortTimeOfDayWeatherComponent::UpdateWind()
{
	if (GetOwnerRole() != ROLE_Authority && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex))
	{
		if (AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner()))
		{
			const FWindWeatherData& WindWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex].WindWeatherData;
			if (WindWeatherData.bOverride_WindDirection && WindWeatherData.bOverride_WindStrength && WindWeatherData.WindDirection.IsValid() && WindWeatherData.WindStrength.IsValid())
			{
				CurrentWindDirection = WindWeatherData.WindDirection.GetValue(TimeOfDayManager->GetTimeOfDay(), FVector::ZeroVector);
				CurrentWindStrength = WindWeatherData.WindStrength.GetValue(TimeOfDayManager->GetTimeOfDay(), 0.0f) * GetBlendTimePercentage();

				if (UMaterialParameterCollectionInstance* ParameterCollectionInstance = GetMaterialParameterCollectionInstance())
				{
					static const FName NAME_WeatherWindDirectionAndStrength(TEXT("WeatherWindDirectionAndStrength"));
					ParameterCollectionInstance->SetVectorParameterValue(NAME_WeatherWindDirectionAndStrength, FLinearColor((float)CurrentWindDirection.X, (float)CurrentWindDirection.Y, (float)CurrentWindDirection.Z, CurrentWindStrength));
				}
			}
		}
	}
}

void UFortTimeOfDayWeatherComponent::UpdatePostProcess()
{
	if (GetOwnerRole() != ROLE_Authority && PostProcessComponent && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex))
	{
		if (AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner()))
		{
			const FGlobalWeatherData& CurrentWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex];
			if (CurrentWeatherData.bOverride_PostProcessBlendWeight && CurrentWeatherData.PostProcessBlendWeight.IsValid())
			{
				PostProcessComponent->Settings = CurrentWeatherData.PostProcessSettings;
				PostProcessComponent->bEnabled = true;
				PostProcessComponent->BlendWeight = CurrentWeatherData.PostProcessBlendWeight.GetValue(TimeOfDayManager->GetTimeOfDay(), 0.0f) * GetBlendTimePercentage();
			}
		}
	}
}

UMaterialParameterCollectionInstance* UFortTimeOfDayWeatherComponent::GetMaterialParameterCollectionInstance() const
{
	UWorld* World = GetWorld();
	if (World == nullptr)
	{
		return nullptr;
	}

	AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner());
	if (TimeOfDayManager == nullptr)
	{
		return nullptr;
	}

	return World->GetParameterCollectionInstance(TimeOfDayManager->GetMaterialParameterCollection());
}

float UFortTimeOfDayWeatherComponent::GetBlendTimePercentage() const
{
	if (WeatherEventData.StartTime < 0.0f || WeatherEventData.EndTime < 0.0f)
	{
		return 0.0f;
	}

	return FMath::Clamp(CurrentBlendTime / BlendTimeLength, 0.0f, 1.0f);
}

int32 UFortTimeOfDayWeatherComponent::GetCurrentWeatherEventIndex() const
{
	return LocalWeatherEventIndex;
}

float UFortTimeOfDayWeatherComponent::GetCurrentWeatherIntensity() const
{
	return GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex) ? 1.0f : 0.0f;
}

FVector UFortTimeOfDayWeatherComponent::GetCurrentWindDirection() const
{
	return CurrentWindDirection;
}

float UFortTimeOfDayWeatherComponent::GetCurrentWindStrength() const
{
	return CurrentWindStrength;
}

EGlobalWeatherState UFortTimeOfDayWeatherComponent::GetWeatherState() const
{
	return WeatherState;
}

bool UFortTimeOfDayWeatherComponent::IsWeatherEventActive() const
{
	return WeatherState != EGlobalWeatherState::Inactive;
}

void UFortTimeOfDayWeatherComponent::ModifyDirectionalLightValues(FDirectionalLightValues& InOutValues, float TimeOfDay) const
{
	if (WeatherState != EGlobalWeatherState::Inactive && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex) && !IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		const FDirectionalLightWeatherData& DirectionalLightWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex].DirectionalLightWeatherData;
		const float BlendPercentage = GetBlendTimePercentage();

		if (DirectionalLightWeatherData.bOverride_DirectionalLightColorBrightness && DirectionalLightWeatherData.DirectionalLightColorBrightness.IsValid())
		{
			InOutValues.Brightness = FMath::Lerp(InOutValues.Brightness, DirectionalLightWeatherData.DirectionalLightColorBrightness.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (DirectionalLightWeatherData.bOverride_VolumetricScatteringIntensity && DirectionalLightWeatherData.VolumetricScatteringIntensity.IsValid())
		{
			InOutValues.VolumetricScatteringIntensity = FMath::Lerp(InOutValues.VolumetricScatteringIntensity, DirectionalLightWeatherData.VolumetricScatteringIntensity.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (DirectionalLightWeatherData.bOverride_DirectionalLightColor && DirectionalLightWeatherData.DirectionalLightColor.IsValid())
		{
			const FColor WeatherLightColor = DirectionalLightWeatherData.DirectionalLightColor.GetValue(TimeOfDay, FLinearColor::Black).ToFColor(true);
			float ColorWeight = 1.0f;
			if (DirectionalLightWeatherData.bOverride_DirectionalLightColorWeight)
			{
				ColorWeight = DirectionalLightWeatherData.DirectionalLightColorWeight.GetValue(TimeOfDay, 1.0f);
			}

			const float ColorAlpha = BlendPercentage * ColorWeight;
			InOutValues.LightColor.R = FMath::Lerp(InOutValues.LightColor.R, WeatherLightColor.R, ColorAlpha);
			InOutValues.LightColor.G = FMath::Lerp(InOutValues.LightColor.G, WeatherLightColor.G, ColorAlpha);
			InOutValues.LightColor.B = FMath::Lerp(InOutValues.LightColor.B, WeatherLightColor.B, ColorAlpha);
			InOutValues.LightColor.A = FMath::Lerp(InOutValues.LightColor.A, WeatherLightColor.A, ColorAlpha);
		}
	}
}

void UFortTimeOfDayWeatherComponent::ModifyExponentialHeightFogValues(FExponentialHeightFogValues& InOutValues, float TimeOfDay) const
{
	if (WeatherState != EGlobalWeatherState::Inactive && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex) && !IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		const FExponentialHeightFogWeatherData& FogWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex].ExponentialHeightFogWeatherData;
		const float BlendPercentage = GetBlendTimePercentage();

		if (FogWeatherData.bOverride_FogDensity && FogWeatherData.FogDensity.IsValid())
		{
			InOutValues.FogDensity = FMath::Lerp(InOutValues.FogDensity, FogWeatherData.FogDensity.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogHeightFalloff && FogWeatherData.FogHeightFalloff.IsValid())
		{
			InOutValues.FogHeightFalloff = FMath::Lerp(InOutValues.FogHeightFalloff, FogWeatherData.FogHeightFalloff.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogMaxOpacity && FogWeatherData.FogMaxOpacity.IsValid())
		{
			InOutValues.FogMaxOpacity = FMath::Lerp(InOutValues.FogMaxOpacity, FogWeatherData.FogMaxOpacity.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogStartDistance && FogWeatherData.FogStartDistance.IsValid())
		{
			InOutValues.StartDistance = FMath::Lerp(InOutValues.StartDistance, FogWeatherData.FogStartDistance.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogDirectionalInscatteringExponent && FogWeatherData.FogDirectionalInscatteringExponent.IsValid())
		{
			InOutValues.DirectionalInscatteringExponent = FMath::Lerp(InOutValues.DirectionalInscatteringExponent, FogWeatherData.FogDirectionalInscatteringExponent.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogDirectionalInscatteringStartDistance && FogWeatherData.FogDirectionalInscatteringStartDistance.IsValid())
		{
			InOutValues.DirectionalInscatteringStartDistance = FMath::Lerp(InOutValues.DirectionalInscatteringStartDistance, FogWeatherData.FogDirectionalInscatteringStartDistance.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogDirectionalInscatteringColor && FogWeatherData.FogDirectionalInscatteringColor.IsValid())
		{
			InOutValues.DirectionalInscatteringColor = FMath::Lerp(InOutValues.DirectionalInscatteringColor, FogWeatherData.FogDirectionalInscatteringColor.GetValue(TimeOfDay, FLinearColor::Black), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogInscatteringColor && FogWeatherData.FogInscatteringColor.IsValid())
		{
			InOutValues.FogInscatteringColor = FMath::Lerp(InOutValues.FogInscatteringColor, FogWeatherData.FogInscatteringColor.GetValue(TimeOfDay, FLinearColor::Black), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogScatteringDistribution && FogWeatherData.FogScatteringDistribution.IsValid())
		{
			InOutValues.VolumetricFogScatteringDistribution = FMath::Lerp(InOutValues.VolumetricFogScatteringDistribution, FogWeatherData.FogScatteringDistribution.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogAlbedo && FogWeatherData.FogAlbedo.IsValid())
		{
			InOutValues.VolumetricFogAlbedo = FMath::Lerp(InOutValues.VolumetricFogAlbedo, FogWeatherData.FogAlbedo.GetValue(TimeOfDay, FLinearColor::Black), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogExtinctionScale && FogWeatherData.FogExtinctionScale.IsValid())
		{
			InOutValues.VolumetricFogExtinctionScale = FMath::Lerp(InOutValues.VolumetricFogExtinctionScale, FogWeatherData.FogExtinctionScale.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_FogDistance && FogWeatherData.FogDistance.IsValid())
		{
			InOutValues.VolumetricFogDistance = FMath::Lerp(InOutValues.VolumetricFogDistance, FogWeatherData.FogDistance.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_SecondFogDensity && FogWeatherData.SecondFogDensity.IsValid())
		{
			InOutValues.SecondFogData.FogDensity = FMath::Lerp(InOutValues.SecondFogData.FogDensity, FogWeatherData.SecondFogDensity.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_SecondFogHeightFalloff && FogWeatherData.SecondFogHeightFalloff.IsValid())
		{
			InOutValues.SecondFogData.FogHeightFalloff = FMath::Lerp(InOutValues.SecondFogData.FogHeightFalloff, FogWeatherData.SecondFogHeightFalloff.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (FogWeatherData.bOverride_SecondHeightFogOffset && FogWeatherData.SecondHeightFogOffset.IsValid())
		{
			InOutValues.SecondFogData.FogHeightOffset = FMath::Lerp(InOutValues.SecondFogData.FogHeightOffset, FogWeatherData.SecondHeightFogOffset.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}
	}
}

void UFortTimeOfDayWeatherComponent::ModifyHeightFogAltitude(FCameraAltitudeAdjustments& InOutAdjustments, float TimeOfDay) const
{
	if (WeatherState != EGlobalWeatherState::Inactive && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex) && !IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		const FHeightFogAltitudeWeatherData& HeightFogAltitudeWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex].HeightFogAltitudeWeatherData;
		const float BlendPercentage = GetBlendTimePercentage();

		if (HeightFogAltitudeWeatherData.bOverride_HeightFogZOffset && HeightFogAltitudeWeatherData.HeightFogZOffset.IsValid())
		{
			InOutAdjustments.HeightFogZOffset = FMath::Lerp(InOutAdjustments.HeightFogZOffset, InOutAdjustments.HeightFogZOffset + HeightFogAltitudeWeatherData.HeightFogZOffset.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}
	}
}

void UFortTimeOfDayWeatherComponent::ModifySkyAtmosphereValues(FSkyAtmosphereValues& InOutValues, float TimeOfDay) const
{
	if (WeatherState != EGlobalWeatherState::Inactive && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex) && !IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		const FSkyAtmosphereWeatherData& SkyAtmosphereWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex].SkyAtmosphereWeatherData;
		const float BlendPercentage = GetBlendTimePercentage();

		if (SkyAtmosphereWeatherData.bOverride_MieScatteringScale && SkyAtmosphereWeatherData.MieScatteringScale.IsValid())
		{
			InOutValues.MieScatteringScale = FMath::Lerp(InOutValues.MieScatteringScale, SkyAtmosphereWeatherData.MieScatteringScale.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (SkyAtmosphereWeatherData.bOverride_MieAbsorptionScale && SkyAtmosphereWeatherData.MieAbsorptionScale.IsValid())
		{
			InOutValues.MieAbsorptionScale = FMath::Lerp(InOutValues.MieAbsorptionScale, SkyAtmosphereWeatherData.MieAbsorptionScale.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}

		if (SkyAtmosphereWeatherData.bOverride_HeightFogContribution && SkyAtmosphereWeatherData.HeightFogContribution.IsValid())
		{
			InOutValues.HeightFogContribution = FMath::Lerp(InOutValues.HeightFogContribution, SkyAtmosphereWeatherData.HeightFogContribution.GetValue(TimeOfDay, 0.0f), BlendPercentage);
		}
	}
}

void UFortTimeOfDayWeatherComponent::ModifySkyMaterial(UMaterialInstanceDynamic* SkyMaterial) const
{
	if (WeatherState != EGlobalWeatherState::Inactive && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex) && !IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		if (UMaterialInstanceDynamic* WeatherSkyMaterial = GlobalWeatherDataArray[LocalWeatherEventIndex].MaterialWeatherData.DynamicSkyMaterialInstance)
		{
			SkyMaterial->K2_InterpolateMaterialInstanceParams(SkyMaterial, WeatherSkyMaterial, GetBlendTimePercentage());
		}
	}
}

void UFortTimeOfDayWeatherComponent::ModifySkyLightValues(FSkyLightValues& InOutValues, float TimeOfDay) const
{
	if (WeatherState != EGlobalWeatherState::Inactive && GlobalWeatherDataArray.IsValidIndex(LocalWeatherEventIndex) && !IsRunningDedicatedServer() && GetNetMode() != NM_DedicatedServer)
	{
		const FSkylightWeatherData& SkylightWeatherData = GlobalWeatherDataArray[LocalWeatherEventIndex].SkylightWeatherData;
		const float BlendPercentage = GetBlendTimePercentage();

		if (SkylightWeatherData.bOverride_SkyLightColor && SkylightWeatherData.SkyLightColor.IsValid())
		{
			const FLinearColor WeatherSkyLightColor = SkylightWeatherData.SkyLightColor.GetValue(TimeOfDay, FLinearColor::Black);
			float ColorWeight = 1.0f;
			if (SkylightWeatherData.bOverride_SkyLightColorWeight)
			{
				ColorWeight = SkylightWeatherData.SkyLightColorWeight.GetValue(TimeOfDay, 1.0f);
			}

			InOutValues.SkyLightColor = FMath::Lerp(InOutValues.SkyLightColor, WeatherSkyLightColor, ColorWeight * BlendPercentage);
		}
	}
}

void UFortTimeOfDayWeatherComponent::OnRep_WeatherEventData()
{
	const EGlobalWeatherState PreviousWeatherState = WeatherState;

	if (WeatherEventData.Index == INDEX_NONE)
	{
		if (LocalWeatherEventIndex != INDEX_NONE)
		{
			WeatherState = EGlobalWeatherState::BlendingOut;

			if (AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner()))
			{
				TimeOfDayManager->OnWeatherEnd(LocalWeatherEventIndex);
			}
		}
	}
	else
	{
		LocalWeatherEventIndex = WeatherEventData.Index;
		WeatherState = EGlobalWeatherState::BlendingIn;

		if (AFortTimeOfDayManager* TimeOfDayManager = Cast<AFortTimeOfDayManager>(GetOwner()))
		{
			TimeOfDayManager->OnWeatherStart(LocalWeatherEventIndex);
		}
	}

	SetupWeatherStateForBlending();

	if (PreviousWeatherState != WeatherState)
	{
		OnWeatherStateChanged.Broadcast(WeatherState);
		OnWeatherChanged.Broadcast(WeatherState, WeatherEventData);
	}
}

void UFortTimeOfDayWeatherComponent::HandleTimeOfDayManagerChanged(TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager, AFortGameState* GameState)
{
	if (TimeOfDayManager && GameState)
	{
		GameState->OnTimeOfDayManagerChanged.RemoveAll(this);
		bWeatherDisabled |= TimeOfDayManager != TScriptInterface<IFortTimeOfDayManagerInterface>(GetOwner());
	}
}

void UFortTimeOfDayWeatherComponent::OnGameStateSet(AGameStateBase* GameState)
{
	SetupForGameState(Cast<AFortGameStateAthena>(GameState));
}

void UFortTimeOfDayWeatherComponent::SetupForGameState(AFortGameStateAthena* GameState)
{
	CachedGameState = GameState;

	if (GameState == nullptr || GameState->IsSpatialGameplayExperience())
	{
		return;
	}

	UFortPlaylistAthena* CurrentPlaylist = GameState->GetCurrentPlaylist();
	if (CurrentPlaylist == nullptr)
	{
		GameState->OnCurrentPlaylistLoaded.AddDynamic(this, &ThisClass::OnPlaylistLoaded);
		return;
	}

	if (CurrentPlaylist->bIgnoreWeatherEvents)
	{
		UE_LOG(LogFortDayNight, VeryVerbose, TEXT("Playlist is set to ignore weather events, not ticking WeatherComponent"));
		return;
	}

	UFortGameInstance* GameInstance = GameState->GetGameInstance<UFortGameInstance>();
	const bool bIsPlayInEditor = GetWorld() ? GetWorld()->IsPlayInEditor() : false;
	const bool bForceWeather = FParse::Param(FCommandLine::Get(), TEXT("ForceWeather"));
	bool bCalendarEventActive = false;

	if (!CalendarEnableEvent.IsEmpty())
	{
		if (GameInstance)
		{
			if (UFortSeasonalEventManager* EventManager = GameInstance->GetEventManager())
			{
				if (EventManager->bWaitingForCalendarData)
				{
					EventManager->OnCalendarUpdated.AddUObject(this, &ThisClass::OnCalendarUpdated);
					if (!bIsPlayInEditor && !bForceWeather)
					{
						return;
					}
				}

				bCalendarEventActive = EventManager->IsEventFlagActive(CalendarEnableEvent);
			}
		}
	}
	else
	{
		bCalendarEventActive = true;
	}

	if (bIsPlayInEditor || bForceWeather || bCalendarEventActive)
	{
		ActivateWeather();
	}
	else
	{
		UE_LOG(LogFortDayNight, VeryVerbose, TEXT("WeatherActive not found in active events, not ticking WeatherComponent"));
	}
}

void UFortTimeOfDayWeatherComponent::OnCalendarUpdated()
{
	if (AActor* Owner = GetOwner())
	{
		if (UFortGameInstance* GameInstance = Owner->GetGameInstance<UFortGameInstance>())
		{
			if (UFortSeasonalEventManager* EventManager = GameInstance->GetEventManager())
			{
				if (EventManager->IsEventFlagActive(CalendarEnableEvent) && !IsComponentTickEnabled())
				{
					ActivateWeather();
				}
			}
		}
	}
}

void UFortTimeOfDayWeatherComponent::OnPlaylistLoaded(FName PlaylistName, const FGameplayTagContainer& PlaylistContextTags)
{
	if (AFortGameStateAthena* GameState = CachedGameState.Get())
	{
		GameState->OnCurrentPlaylistLoaded.RemoveAll(this);
		SetupForGameState(GameState);
	}
}

void UFortTimeOfDayWeatherComponent::ForceStartWeatherEvent(int32 WeatherEventIndex, float Duration)
{
	if (bWeatherDisabled || bWeatherEventsDisabledByCheat)
	{
		return;
	}

	if (!GlobalWeatherDataArray.IsValidIndex(WeatherEventIndex))
	{
		UE_LOG(LogFortDayNight, VeryVerbose, TEXT("ForceStartWeatherEvent - %d not a valid weather event index, %d entries in GlobalWeatherDataArray"), WeatherEventIndex, GlobalWeatherDataArray.Num());
		return;
	}

	const float CurrentTime = UFortKismetLibrary::GetServerWorldTimeSeconds(GetWorld());
	FGlobalWeatherData& WeatherData = GlobalWeatherDataArray[WeatherEventIndex];

	WeatherEventData.StartTime = CurrentTime;
	WeatherState = EGlobalWeatherState::Active;
	LocalWeatherEventIndex = WeatherEventIndex;
	WeatherEventData.Index = WeatherEventIndex;
	WeatherEventData.EndTime = CurrentTime + Duration;
	WeatherEventData.BlendInDuration = FMath::FRandRange(WeatherData.BlendInMin.GetValue(), WeatherData.BlendInMax.GetValue());
	WeatherEventData.BlendOutDuration = FMath::FRandRange(WeatherData.BlendOutMin.GetValue(), WeatherData.BlendOutMax.GetValue());
	MARK_PROPERTY_DIRTY_FROM_NAME(UFortTimeOfDayWeatherComponent, WeatherEventData, this);

	if (AActor* Owner = GetOwner())
	{
		Owner->FlushNetDormancy();
	}

	WeatherData.TimeForNextAttempt = CurrentTime + Duration;

	OnWeatherStateChanged.Broadcast(WeatherState);
	OnWeatherChanged.Broadcast(WeatherState, WeatherEventData);
}

#if WITH_EDITOR
void UFortTimeOfDayWeatherComponent::ApplyEditorWeatherSettings(const FTimeOfDayEditorWeatherSettings& InSettings)
{
	if (GlobalWeatherDataArray.IsValidIndex(InSettings.WeatherEventIndex))
	{
		WeatherState = EGlobalWeatherState::Active;
		WeatherEventData.Index = InSettings.WeatherEventIndex;
		WeatherEventData.StartTime = 0.0f;
		WeatherEventData.EndTime = 0.0f;
		WeatherEventData.BlendInDuration = 1.0f;
		WeatherEventData.BlendOutDuration = 1.0f;
		LocalWeatherEventIndex = InSettings.WeatherEventIndex;
		CurrentBlendTime = InSettings.WeatherEventBlendPercentage;
		TargetBlendTime = 1.0f;
		BlendTimeLength = 1.0f;
	}
	else
	{
		WeatherState = EGlobalWeatherState::Inactive;
		WeatherEventData = FFortReplicatedWeatherEventData();
		LocalWeatherEventIndex = INDEX_NONE;
		CurrentBlendTime = -1.0f;
		TargetBlendTime = -1.0f;
		BlendTimeLength = -1.0f;
	}

	MARK_PROPERTY_DIRTY_FROM_NAME(UFortTimeOfDayWeatherComponent, WeatherEventData, this);
}
#endif
