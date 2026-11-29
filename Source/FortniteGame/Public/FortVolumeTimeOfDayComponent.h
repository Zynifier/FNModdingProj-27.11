// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "Math/Color.h"
#include "FortPropertyOverrideData.h"
#include "FortTimeOfDayManager.h"
#include "FortGameStateBase.h"
#include "GameFramework/GameplayMessageTypes.h"
#include "GameplayEventRouterTypes.h"
#include "Building/SpatialGameplay/SpatialEnterExitContext.h"
#include "FortVolumeTimeOfDayComponent.generated.h"

class AActor;
class AFortPlayerControllerSpectating;
class AFortPlayerState;
class AInfo;
class IFortTimeOfDayManagerInterface;
class UDaySequence;
class UDaySequenceModifierComponent;
class UObject;
class UPostProcessComponent;

USTRUCT()
struct FFortVolumeDaySequenceModifierData
{
	GENERATED_BODY()

public:
	bool bIsModifierEnabled = false;

	UPROPERTY(Transient)
	FTimeOfDayDirectOverrides Overrides;

	UPROPERTY(Transient)
	float TimeOfDay = -1.f;

	UPROPERTY(Transient)
	float TimeOfDaySpeed = -1.f;

};

USTRUCT()
struct FFortVolumeTimeOfDayConfig
{
	GENERATED_BODY()

public:
	FFortVolumeTimeOfDayConfig()
		: bShouldOverrideTimeOfDay(false)
		, bUseRandomTimeOfDay(false)
	{
	}

	UPROPERTY(Transient)
	uint8 bShouldOverrideTimeOfDay : 1;

	UPROPERTY(Transient)
	uint8 bUseRandomTimeOfDay : 1;

};

UCLASS(Config=Game, ClassGroup=("Custom"), meta=(BlueprintSpawnableComponent))
class UFortVolumeTimeOfDayComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFortVolumeTimeOfDayComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UFUNCTION(BlueprintCallable)
	void ApplyInhibitorFogOverrides(float FogDensity, FLinearColor FogColor);

	UFUNCTION(BlueprintCallable)
	void ApplyTimeOfDayComponentSettings(bool bShouldSwitch = true);

	UFUNCTION(BlueprintCallable)
	static TScriptInterface<IFortTimeOfDayManagerInterface> GetTimeOfDayManager(AActor* TimeOfDayComponentOwner);

	UFUNCTION(BlueprintPure)
	TScriptInterface<IFortTimeOfDayManagerInterface> GetVolumeTimeOfDayManager() const;

	UFUNCTION(BlueprintCallable)
	void SwitchToGlobalTODManager();

	UFUNCTION(BlueprintCallable)
	void SwitchToLocalTODManager();

	UFUNCTION(BlueprintCallable)
	static TScriptInterface<IFortTimeOfDayManagerInterface> TryGetTimeOfDayManager(AActor* TimeOfDayComponentOwner);

protected:
	UPROPERTY(EditAnywhere, Category="FortVolumeTimeOfDayComponent")
	bool bUseEditorOverrideData = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(ClampMax="24.000000", ClampMin="0.000000", EditCondition="bUseEditorOverrideData"))
	float TimeOverride = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bUseEditorOverrideData"))
	float SpeedOverride = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bUseEditorOverrideData", InlineEditConditionToggle))
	bool bOverrideLightIntensity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bOverrideLightIntensity"))
	float LightIntensityOverride = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bUseEditorOverrideData", InlineEditConditionToggle))
	bool bOverrideLightColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bOverrideLightColor"))
	FLinearColor LightColorOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bUseEditorOverrideData", InlineEditConditionToggle))
	bool bOverrideFogDensity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bOverrideFogDensity"))
	float FogDensityOverride = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bUseEditorOverrideData", InlineEditConditionToggle))
	bool bOverrideFogColor = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bOverrideFogColor"))
	FLinearColor FogColorOverride;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bUseEditorOverrideData", InlineEditConditionToggle))
	bool bOverridePostProcess = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="FortVolumeTimeOfDayComponent", meta=(EditCondition="bOverridePostProcess"))
	TSubclassOf<UObject> PostProcessOverride = nullptr;

	UPROPERTY(EditAnywhere, Config, Category="FortVolumeTimeOfDayComponent", meta=(MustImplement="/Script/FortniteGame.FortTimeOfDayManagerInterface"))
	TSoftClassPtr<AInfo> OverrideTODClass;

	UPROPERTY(EditAnywhere, Config, Category="FortVolumeTimeOfDayComponent")
	bool bSplitscreenUseOverrideTODClass;

	UPROPERTY(EditAnywhere, Category="FortVolumeTimeOfDayComponent")
	TObjectPtr<UDaySequence> DaySequenceOverride = nullptr;

	UPROPERTY(EditAnywhere, Config, Category="FortVolumeTimeOfDayComponent")
	bool bDirectlyTrackLocalViewTarget = false;

	UPROPERTY(EditAnywhere, Config, Category="FortVolumeTimeOfDayComponent")
	bool bDirectlyTrackLocalCameraPosition = false;

	UPROPERTY(EditAnywhere, Config, Category="FortVolumeTimeOfDayComponent", meta=(ClampMin="0"))
	float LocalTrackingTickRate = 0.1f;

	UPROPERTY(EditAnywhere, Config, Category="FortVolumeTimeOfDayComponent", meta=(ClampMin="1"))
	float LocalTrackingOverlapRadius = 5.f;

private:
	FGameplayEventListenerBackwardCompatibleHandle PlayerEnteredSpatialGameplayActorHandle;

	FGameplayEventListenerBackwardCompatibleHandle PlayerExitedSpatialGameplayActorHandle;

	UFUNCTION()
	void CreateLocalTimeOfDayManager();

	UFUNCTION()
	void HandleViewTargetChanged();

	UFUNCTION()
	void MutatorSettingsChanged(const FPropertyOverrideData& OverrideData);

	UFUNCTION()
	void OnRep_DaySequenceModifierData();

	UFUNCTION()
	void OnRep_TimeOfDayConfig();

	UFUNCTION()
	void OnRep_TimeOfDayManager();

	UFUNCTION()
	void SpectatorFollowedPlayerChanged(AFortPlayerControllerSpectating* SpectatorPC, AFortPlayerState* NewFollowedPlayer);

	UFUNCTION()
	void UpdateLocalTracking();

	void SetupLocalTODManager();

	void TeardownLocalTODManager();

	void HandleGlobalTimeOfDayManagerChanged(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager);

	void PlayerEnteredSpatialGameplayActor(FEventMessageTag Channel, const FPlayerEnterSpatialActorContext& PlayerEnterSpatialActorContext);

	void PlayerExitedSpatialGameplayActor(FEventMessageTag Channel, const FPlayerExitSpatialActorContext& PlayerExitSpatialActorContext);

	UPROPERTY(Transient, ReplicatedUsing=OnRep_TimeOfDayManager)
	TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager;

	UPROPERTY(Transient, ReplicatedUsing=OnRep_TimeOfDayConfig)
	FFortVolumeTimeOfDayConfig TimeOfDayConfig;

	UPROPERTY(Transient, ReplicatedUsing=OnRep_DaySequenceModifierData)
	FFortVolumeDaySequenceModifierData DaySequenceModifierData;

	UPROPERTY(Transient, Export, meta=(EditInline="true"))
	TObjectPtr<UDaySequenceModifierComponent> DaySequenceModifierComponent = nullptr;

	UPROPERTY(Transient, Export, meta=(EditInline="true"))
	TObjectPtr<UPostProcessComponent> OverridePostProcessComponent = nullptr;

public:
	FOnTimeOfDayManagerChanged OnTimeOfDayManagerChanged;

private:
	UPROPERTY(Transient)
	bool bIsOverridingTimeOfDay;

	FTimerHandle LocalTrackingTimerHandle;

};
