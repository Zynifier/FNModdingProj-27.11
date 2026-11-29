// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortTimeOfDayManagerInterface.h"
#include "FortniteGame.h"
#include "Engine/World.h"
#include "FortKismetLibrary.h"
#include "NativeGameplayTags.h"

static TAutoConsoleVariable<int32> CVarDisablePlayerOutlinesMaterial(
	TEXT("Fort.DisablePlayerOutlinesMaterial"),
	0,
	TEXT("Disable 'Base Post-Process material' which is used for player outlines"),
	ECVF_Scalability);

float GTimeAllowedToProcessDayPhaseChangeEventsPerFrame = 0.0001f;
static FAutoConsoleVariableRef CVarTimeAllowedToProcessDayPhaseChangeEventsPerFrame(
	TEXT("TimeOfDayManager.TimeAllowedToProcessDayPhaseChangeEventsPerFrame"),
	GTimeAllowedToProcessDayPhaseChangeEventsPerFrame,
	TEXT("Time allowed per-frame to process OnDayPhaseChanged events.  Note that the actual time can exceed this; at least 1 object will be processed every frame, and object processing will complete for any object that starts processing."),
	ECVF_Default);

UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TimeOfDay_Morning, "TimeOfDay.Morning");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TimeOfDay_Day, "TimeOfDay.Day");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TimeOfDay_Evening, "TimeOfDay.Evening");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_TimeOfDay_Night, "TimeOfDay.Night");

FString IFortTimeOfDayManagerInterface::GetNameOfPhase(EFortDayPhase DayPhase)
{
	switch (DayPhase)
	{
	case EFortDayPhase::Morning:
		return TEXT("Morning");
	case EFortDayPhase::Day:
		return TEXT("Day");
	case EFortDayPhase::Evening:
		return TEXT("Evening");
	case EFortDayPhase::Night:
		return TEXT("Night");
	default:
		UE_LOG(LogFortDayNight, Warning, TEXT("Invalid phase of day in IFortTimeOfDayManagerInterface::GetNameOfPhase()."));
		return TEXT("Unknown");
	}
}

bool IFortTimeOfDayManagerInterface::ShouldHaveTimeOfDayManagerInWorld(const UWorld* World)
{
	switch (World->WorldType)
	{
	case EWorldType::None:
	case EWorldType::EditorPreview:
	case EWorldType::GamePreview:
		return false;
	case EWorldType::Game:
	case EWorldType::Editor:
	case EWorldType::PIE:
	case EWorldType::Inactive:
		return true;
	default:
		ensureMsgf(false, TEXT("Unknown WorldType in AFortTimeOfDayManager::ShouldHaveTimeOfDayManagerInWorld."));
		return false;
	}
}

bool IFortTimeOfDayManagerInterface::GetPhaseAsTag(const EFortDayPhase& DayPhase, FGameplayTag& OutTag)
{
	switch (DayPhase)
	{
	case EFortDayPhase::Morning:
		OutTag = TAG_TimeOfDay_Morning;
		return true;
	case EFortDayPhase::Day:
		OutTag = TAG_TimeOfDay_Day;
		return true;
	case EFortDayPhase::Evening:
		OutTag = TAG_TimeOfDay_Evening;
		return true;
	case EFortDayPhase::Night:
		OutTag = TAG_TimeOfDay_Night;
		return true;
	default:
		UE_LOG(LogFortDayNight, Warning, TEXT("Invalid day phase in IFortTimeOfDayManagerInterface::GetPhaseAsTag()"));
		OutTag = FGameplayTag();
		return false;
	}
}

bool IFortTimeOfDayManagerInterface::RegisterForDayPhaseChanges(UObject* WorldContextObject, const FDayNightPhaseChangeBlueprintEventSignature& Delegate)
{
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(WorldContextObject);
	if (!TimeOfDayManager)
	{
		return false;
	}

	TimeOfDayManager->AddDayPhaseChangedDelegate(Delegate, true);
	return true;
}

bool IFortTimeOfDayManagerInterface::UnregisterForDayPhaseChanges(UObject* WorldContextObject)
{
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(WorldContextObject);
	if (!TimeOfDayManager)
	{
		return false;
	}

	TimeOfDayManager->RemoveDayPhaseChangedDelegate(WorldContextObject);
	return true;
}

bool IFortTimeOfDayManagerInterface::IsPlayerOutlinesMaterialEnabled()
{
	return CVarDisablePlayerOutlinesMaterial.GetValueOnAnyThread() == 0;
}

EFortDayPhase IFortTimeOfDayManagerInterface::CalculateDayPhase() const
{
	const float CurrentTimeOfDay = GetTimeOfDay();

	uint8 PhaseIndex = 0;
	while (CurrentTimeOfDay >= GetTimePhaseBegins((EFortDayPhase)PhaseIndex))
	{
		if (++PhaseIndex >= (uint8)EFortDayPhase::NumPhases)
		{
			return EFortDayPhase::Night;
		}
	}

	if (PhaseIndex != 0)
	{
		return (EFortDayPhase)(PhaseIndex - 1);
	}

	return EFortDayPhase::Night;
}

FString IFortTimeOfDayManagerInterface::GetTimeOfDayAsString() const
{
	const float CurrentTimeOfDay = GetTimeOfDay();
	return FString::Printf(TEXT("%02d:%02d"), (int32)CurrentTimeOfDay, (int32)(CurrentTimeOfDay * 60.0f - (float)(int32)CurrentTimeOfDay * 60.0f));
}

EFortDayPhase IFortTimeOfDayManagerInterface::GetPreviousDayPhase() const
{
	switch (GetCurrentDayPhase())
	{
	case EFortDayPhase::Morning:
		return EFortDayPhase::Night;
	case EFortDayPhase::Day:
		return EFortDayPhase::Morning;
	case EFortDayPhase::Evening:
		return EFortDayPhase::Day;
	case EFortDayPhase::Night:
		return EFortDayPhase::Evening;
	case EFortDayPhase::NumPhases:
		UE_LOG(LogFortDayNight, Warning, TEXT("Invalid day phase value."));
		break;
	default:
		UE_LOG(LogFortDayNight, Warning, TEXT("Day phase value does not exist."));
		break;
	}

	return EFortDayPhase::NumPhases;
}

void IFortTimeOfDayManagerInterface::RegisterForDayPhaseChangedEvent(FDayNightPhaseChangeBlueprintEventSignature DelegateSignature, const bool bMakeInitialCall)
{
	AddDayPhaseChangedDelegate(DelegateSignature, bMakeInitialCall);
}

void IFortTimeOfDayManagerInterface::UnregisterForDayPhaseChangedEvent(UObject* EventReceiver)
{
	RemoveDayPhaseChangedDelegate(EventReceiver);
}

float IFortTimeOfDayManagerInterface::GetTimeOfDay() const
{
	return 0.0f;
}

bool IFortTimeOfDayManagerInterface::SetTimeOfDay(const float InTimeOfDay)
{
	return false;
}

float IFortTimeOfDayManagerInterface::GetTimePerCycle() const
{
	return 0.0f;
}

float IFortTimeOfDayManagerInterface::GetDefaultTimeOfDaySpeed() const
{
	return 0.0f;
}

float IFortTimeOfDayManagerInterface::GetTimeOfDaySpeed() const
{
	return 0.0f;
}

bool IFortTimeOfDayManagerInterface::SetTimeOfDaySpeed(const float InTimeOfDaySpeed)
{
	return false;
}

bool IFortTimeOfDayManagerInterface::SetTimeOfDaySpeedFactor(const float NewTimeOfDaySpeedFactor, const bool bForceSet)
{
	return false;
}

void IFortTimeOfDayManagerInterface::SetTimeOfDayManagerVisibility(const bool bVisible)
{
}

bool IFortTimeOfDayManagerInterface::IsVisible() const
{
	return false;
}

EFortDayPhase IFortTimeOfDayManagerInterface::GetCurrentDayPhase() const
{
	return EFortDayPhase::NumPhases;
}

float IFortTimeOfDayManagerInterface::GetTimePhaseBegins(EFortDayPhase DayPhase) const
{
	return 0.0f;
}

float IFortTimeOfDayManagerInterface::GetFloatHoursUntilDayPhase(EFortDayPhase DayPhase) const
{
	return 0.0f;
}

float IFortTimeOfDayManagerInterface::GetTimeAtMiddleOfDayPhase(EFortDayPhase DayPhase) const
{
	return 0.0f;
}

bool IFortTimeOfDayManagerInterface::AddDayPhaseChangedDelegate(const FDayNightPhaseChangeBlueprintEventSignature& Delegate, const bool bMakeInitialCall)
{
	return false;
}

bool IFortTimeOfDayManagerInterface::RemoveDayPhaseChangedDelegate(UObject* EventReceiver)
{
	return false;
}

FGuid IFortTimeOfDayManagerInterface::RegisterPhaseHitCallback(FScriptDelegate Callback, EFortDayPhase DayPhase, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio)
{
	return RegisterTimeHitCallback(Callback, GetTimePhaseBegins(DayPhase), bRecurring, bBlockTriggeringThisCycle, Prio);
}

FGuid IFortTimeOfDayManagerInterface::RegisterTimeHitCallback(FScriptDelegate Callback, float InTimeOfDay, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio)
{
	return FGuid();
}

void IFortTimeOfDayManagerInterface::SetTimeOfDayHitCallbacks(const TArray<FFortTimeOfDayHitCallback>& Callbacks)
{
}

UFortTimeOfDayWeatherComponent* IFortTimeOfDayManagerInterface::GetWeatherComponent() const
{
	return nullptr;
}

void IFortTimeOfDayManagerInterface::RegisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature)
{
}

void IFortTimeOfDayManagerInterface::UnregisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature)
{
}

UMaterialParameterCollection* IFortTimeOfDayManagerInterface::GetMaterialParameterCollection() const
{
	return nullptr;
}

bool IFortTimeOfDayManagerInterface::OverridePostProcessMaterial(UMaterialInterface* NewPostProcessMaterial)
{
	return false;
}

UMaterialInstanceDynamic* IFortTimeOfDayManagerInterface::GetPostProcessMaterial() const
{
	return nullptr;
}

void IFortTimeOfDayManagerInterface::SetPostProcessMaterialEnabled(bool bEnabled)
{
}

bool IFortTimeOfDayManagerInterface::IsPostProcessMaterialEnabled() const
{
	return false;
}

void IFortTimeOfDayManagerInterface::ForceTimeStarted()
{
}

void IFortTimeOfDayManagerInterface::FastForwardToTime(float FastForwardTimeOfDay, float FastForwardSpeed, float RestoreSpeed)
{
}

void IFortTimeOfDayManagerInterface::FastForwardToTime_ByDuration(float FastForwardTimeOfDay, float FastForwardDuration, float RestoreSpeed)
{
}

void IFortTimeOfDayManagerInterface::ForceResetTimeOfDaySpeed()
{
}

bool IFortTimeOfDayManagerInterface::IsLocalTimeOfDayManager() const
{
	return false;
}

void IFortTimeOfDayManagerInterface::SetIsLocalTimeOfDayManager(bool bIsLocal)
{
}

void IFortTimeOfDayManagerInterface::UpdateLighting(float DeltaSeconds)
{
}

UStaticMeshComponent* IFortTimeOfDayManagerInterface::GetSkyDomeMeshComponent() const
{
	return nullptr;
}

UDirectionalLightComponent* IFortTimeOfDayManagerInterface::GetDirectionalLightComponent() const
{
	return nullptr;
}

UExponentialHeightFogComponent* IFortTimeOfDayManagerInterface::GetHeightFogComponent() const
{
	return nullptr;
}

#if WITH_EDITOR
FTimeOfDayEditorViewSettings IFortTimeOfDayManagerInterface::GetEditorViewSettings() const
{
	return FTimeOfDayEditorViewSettings();
}

void IFortTimeOfDayManagerInterface::SetEditorViewSettings(const FTimeOfDayEditorViewSettings& InSettings)
{
}

void IFortTimeOfDayManagerInterface::SetEditorWeatherSettings(const FTimeOfDayEditorWeatherSettings& InSettings)
{
}

void IFortTimeOfDayManagerInterface::SetVisibleInEditor(bool bVisible)
{
}

void IFortTimeOfDayManagerInterface::UpdateHiddenEditorViews()
{
}
#endif

bool IFortTimeOfDayManagerInterface::IsSkipNightEnabled() const
{
	return false;
}

void IFortTimeOfDayManagerInterface::SetSkipNight(bool bInSkipNight)
{
}
