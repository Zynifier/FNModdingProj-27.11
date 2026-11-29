// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GameplayTagContainer.h"
#include "FortTimeOfDayEditorViewSettings.h"
#include "TimeOfDay/FortDayPhase.h"
#include "FortTimeOfDayManagerInterface.generated.h"

class IFortTimeOfDayManagerInterface;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UFortTimeOfDayWeatherComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMaterialParameterCollection;
class UObject;
class UStaticMeshComponent;
class UWorld;
enum class EFortDayPhase : uint8;

UDELEGATE()
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FDayNightPhaseChangeBlueprintEventSignature, EFortDayPhase, CurrentDayPhase, EFortDayPhase, PreviousDayPhase, bool, bAtCreation);

UDELEGATE()
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FDayNightPhaseChangeSignature, EFortDayPhase, CurrentDayPhase, EFortDayPhase, PreviousDayPhase, bool, bAtCreation);

UDELEGATE()
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimeOfDayManagerUpdated, TScriptInterface<IFortTimeOfDayManagerInterface>, TimeOfDayManager);

UDELEGATE()
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnWeatherComponentSetBlueprintEventSignature, UFortTimeOfDayWeatherComponent*, WeatherComponent);

UDELEGATE()
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWeatherComponentSetSignature, UFortTimeOfDayWeatherComponent*, WeatherComponent);

extern FORTNITEGAME_API float GTimeAllowedToProcessDayPhaseChangeEventsPerFrame;

struct FFortTimeOfDayHitCallback
{
	FScriptDelegate Callback;
	float TimeOfDay = -1.0f;
	EFortDayPhase DayPhase = EFortDayPhase::Morning;
	bool bRecurring = false;
	bool bBlockTriggeringThisCycle = false;
	FGuid Handle;
	EFortDayPhasePrio::Type Prio = EFortDayPhasePrio::Default;
};

UINTERFACE(MinimalAPI, BlueprintType, NotBlueprintable)
class UFortTimeOfDayManagerInterface : public UInterface
{
	GENERATED_BODY()
};

class FORTNITEGAME_API IFortTimeOfDayManagerInterface
{
	GENERATED_BODY()

public:
	static FString GetNameOfPhase(EFortDayPhase DayPhase);

	static bool ShouldHaveTimeOfDayManagerInWorld(const UWorld* World);

	static bool GetPhaseAsTag(const EFortDayPhase& DayPhase, FGameplayTag& OutTag);

	static bool RegisterForDayPhaseChanges(UObject* WorldContextObject, const FDayNightPhaseChangeBlueprintEventSignature& Delegate);

	static bool UnregisterForDayPhaseChanges(UObject* WorldContextObject);

	static bool IsPlayerOutlinesMaterialEnabled();

	EFortDayPhase CalculateDayPhase() const;

	virtual FString GetTimeOfDayAsString() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual EFortDayPhase GetPreviousDayPhase() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual void RegisterForDayPhaseChangedEvent(UPARAM(DisplayName="Event") FDayNightPhaseChangeBlueprintEventSignature DelegateSignature, const bool bMakeInitialCall = false);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual void UnregisterForDayPhaseChangedEvent(UObject* EventReceiver);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual float GetTimeOfDay() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="TimeOfDay")
	virtual bool SetTimeOfDay(const float InTimeOfDay);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual float GetTimePerCycle() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual float GetDefaultTimeOfDaySpeed() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual float GetTimeOfDaySpeed() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="TimeOfDay")
	virtual bool SetTimeOfDaySpeed(const float InTimeOfDaySpeed);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="TimeOfDay")
	virtual bool SetTimeOfDaySpeedFactor(const float NewTimeOfDaySpeedFactor, const bool bForceSet = true);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay", meta=(WorldContext="WorldContextObject"))
	virtual void SetTimeOfDayManagerVisibility(const bool bVisible);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual bool IsVisible() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual EFortDayPhase GetCurrentDayPhase() const;

	virtual float GetTimePhaseBegins(EFortDayPhase DayPhase) const;

	virtual float GetFloatHoursUntilDayPhase(EFortDayPhase DayPhase) const;

	virtual float GetTimeAtMiddleOfDayPhase(EFortDayPhase DayPhase) const;

	virtual bool AddDayPhaseChangedDelegate(const FDayNightPhaseChangeBlueprintEventSignature& Delegate, const bool bMakeInitialCall);

	virtual bool RemoveDayPhaseChangedDelegate(UObject* EventReceiver);

	virtual FGuid RegisterPhaseHitCallback(FScriptDelegate Callback, EFortDayPhase DayPhase, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio);

	virtual FGuid RegisterTimeHitCallback(FScriptDelegate Callback, float InTimeOfDay, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio);

	virtual void SetTimeOfDayHitCallbacks(const TArray<FFortTimeOfDayHitCallback>& Callbacks);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual UFortTimeOfDayWeatherComponent* GetWeatherComponent() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual void RegisterForWeatherComponentSetEvent(UPARAM(DisplayName="Event") FOnWeatherComponentSetBlueprintEventSignature DelegateSignature);

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual void UnregisterForWeatherComponentSetEvent(UPARAM(DisplayName="Event") FOnWeatherComponentSetBlueprintEventSignature DelegateSignature);

	virtual UMaterialParameterCollection* GetMaterialParameterCollection() const;

	virtual bool OverridePostProcessMaterial(UMaterialInterface* NewPostProcessMaterial);

	virtual UMaterialInstanceDynamic* GetPostProcessMaterial() const;

	virtual void SetPostProcessMaterialEnabled(bool bEnabled);

	virtual bool IsPostProcessMaterialEnabled() const;

	virtual void ForceTimeStarted();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="TimeOfDay")
	virtual void FastForwardToTime(float FastForwardTimeOfDay, float FastForwardSpeed, float RestoreSpeed = -1.000000f);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="TimeOfDay")
	virtual void FastForwardToTime_ByDuration(float FastForwardTimeOfDay, float FastForwardDuration, float RestoreSpeed = -1.000000f);

	virtual void ForceResetTimeOfDaySpeed();

	virtual bool IsLocalTimeOfDayManager() const;

	virtual void SetIsLocalTimeOfDayManager(bool bIsLocal);

	virtual void UpdateLighting(float DeltaSeconds);

	virtual UStaticMeshComponent* GetSkyDomeMeshComponent() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual UDirectionalLightComponent* GetDirectionalLightComponent() const;

	UFUNCTION(BlueprintCallable, Category="TimeOfDay")
	virtual UExponentialHeightFogComponent* GetHeightFogComponent() const;

#if WITH_EDITOR
	virtual FTimeOfDayEditorViewSettings GetEditorViewSettings() const;

	virtual void SetEditorViewSettings(const FTimeOfDayEditorViewSettings& InSettings);

	virtual void SetEditorWeatherSettings(const FTimeOfDayEditorWeatherSettings& InSettings);

	virtual void SetVisibleInEditor(bool bVisible);

	virtual void UpdateHiddenEditorViews();
#endif

	virtual bool IsSkipNightEnabled() const;

	virtual void SetSkipNight(bool bInSkipNight);

};
