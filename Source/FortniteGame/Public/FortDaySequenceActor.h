// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/MathFwd.h"
#include "UObject/ObjectKey.h"
#include "DaySequenceActor.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortDaySequenceActor.generated.h"

class AGameStateBase;
class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;
class UNiagaraComponent;
class USceneComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class UStaticMeshComponent;
class UTextureCube;
class UVolumetricCloudComponent;

USTRUCT()
struct FFortDayPhaseData
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category="DayNightCycle", meta=(ClampMax="23.99", ClampMin="0", UIMax="23.99", UIMin="0.0"))
	float StartTime;

};

UCLASS(Config=Game, Transient, NotPlaceable, MinimalAPI, BlueprintType, Blueprintable, HideCategories=("Input", "Movement", "Collision", "Rendering", "HLOD", "WorldPartition", "DataLayers", "Transformation"), ShowCategories=("Input|MouseInput", "Input|TouchInput"))
class AFortDaySequenceActor : public ADaySequenceActor, public IFortTimeOfDayManagerInterface
{
	GENERATED_BODY()

public:
	AFortDaySequenceActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void PostInitProperties() override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif
	virtual void SetActorHiddenInGame(bool bNewHidden) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
#if WITH_EDITOR
	virtual bool IsSelectable() const override;
#endif
	virtual void Tick(float DeltaSeconds) override;
	virtual void PostInitializeComponents() override;
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Destroyed() override;

	virtual float GetTimeOfDay() const override;
	virtual bool SetTimeOfDay(const float InTimeOfDay) override;
	virtual float GetTimePerCycle() const override;
	virtual float GetDefaultTimeOfDaySpeed() const override;
	virtual float GetTimeOfDaySpeed() const override;
	virtual bool SetTimeOfDaySpeed(const float InTimeOfDaySpeed) override;
	virtual bool SetTimeOfDaySpeedFactor(const float NewTimeOfDaySpeedFactor, const bool bForceSet = true) override;
	virtual void SetTimeOfDayManagerVisibility(const bool bVisible) override;
	virtual bool IsVisible() const override;
	virtual EFortDayPhase GetCurrentDayPhase() const override;
	virtual float GetTimePhaseBegins(EFortDayPhase DayPhase) const override;
	virtual float GetFloatHoursUntilDayPhase(EFortDayPhase DayPhase) const override;
	virtual float GetTimeAtMiddleOfDayPhase(EFortDayPhase DayPhase) const override;
	virtual bool AddDayPhaseChangedDelegate(const FDayNightPhaseChangeBlueprintEventSignature& Delegate, const bool bMakeInitialCall) override;
	virtual bool RemoveDayPhaseChangedDelegate(UObject* EventReceiver) override;
	virtual FGuid RegisterPhaseHitCallback(FScriptDelegate Callback, EFortDayPhase DayPhase, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio) override;
	virtual FGuid RegisterTimeHitCallback(FScriptDelegate Callback, float InTimeOfDay, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio) override;
	virtual void SetTimeOfDayHitCallbacks(const TArray<FFortTimeOfDayHitCallback>& Callbacks) override;
	virtual UFortTimeOfDayWeatherComponent* GetWeatherComponent() const override;
	virtual void RegisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature) override;
	virtual void UnregisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature) override;
	virtual UMaterialParameterCollection* GetMaterialParameterCollection() const override;
	virtual bool OverridePostProcessMaterial(UMaterialInterface* NewPostProcessMaterial) override;
	virtual UMaterialInstanceDynamic* GetPostProcessMaterial() const override;
	virtual void SetPostProcessMaterialEnabled(bool bEnabled) override;
	virtual bool IsPostProcessMaterialEnabled() const override;
	virtual void ForceTimeStarted() override;
	virtual void FastForwardToTime(float FastForwardTimeOfDay, float FastForwardSpeed, float RestoreSpeed = -1.000000f) override;
	virtual void FastForwardToTime_ByDuration(float FastForwardTimeOfDay, float FastForwardDuration, float RestoreSpeed = -1.000000f) override;
	virtual void ForceResetTimeOfDaySpeed() override;
	virtual bool IsLocalTimeOfDayManager() const override;
	virtual void SetIsLocalTimeOfDayManager(bool bIsLocal) override;
	virtual void UpdateLighting(float DeltaSeconds) override;
	virtual UStaticMeshComponent* GetSkyDomeMeshComponent() const override;
	virtual UDirectionalLightComponent* GetDirectionalLightComponent() const override;
	virtual UExponentialHeightFogComponent* GetHeightFogComponent() const override;
#if WITH_EDITOR
	virtual FTimeOfDayEditorViewSettings GetEditorViewSettings() const override;
	virtual void SetEditorViewSettings(const FTimeOfDayEditorViewSettings& InSettings) override;
	virtual void SetEditorWeatherSettings(const FTimeOfDayEditorWeatherSettings& InSettings) override;
	virtual void SetVisibleInEditor(bool bVisible) override;
	virtual void UpdateHiddenEditorViews() override;
#endif
	virtual bool IsSkipNightEnabled() const override;
	virtual void SetSkipNight(bool bInSkipNight) override;

	USkyLightComponent* GetSkyLightComponent() const;

	UPROPERTY(EditAnywhere, Category="Sequence")
	TMap<FName, FDaySequenceAssetData> ScalabilitySequences;

protected:
	virtual void BeginPlay() override;

	virtual void UpdateRootSequence() override;
	virtual void InitializeRootSequence() override;
	virtual void SequencePlayerUpdated(float CurrentTime, float PreviousTime) override;

	UFUNCTION(meta=(CallInEditor="true"))
	void HandleAntiAliasingQualityChanged();

	UFUNCTION(meta=(CallInEditor="true"))
	void HandleEffectsQualityChanged();

	UFUNCTION(meta=(CallInEditor="true"))
	void HandleGlobalIlluminationQualityChanged();

	UFUNCTION(meta=(CallInEditor="true"))
	void HandlePostProcessQualityChanged();

	UFUNCTION(meta=(CallInEditor="true"))
	void HandleReflectionQualityChanged();

	UFUNCTION(meta=(CallInEditor="true"))
	void HandleShadowQualityChanged();

	UFUNCTION(meta=(CallInEditor="true"))
	void HandleTextureQualityChanged();

	UFUNCTION(meta=(CallInEditor="true"))
	void HandleViewDistanceQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnAntiAliasingQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnEffectsQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnGlobalIlluminationQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnPostProcessQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnReflectionQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnShadowQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnTextureQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, meta=(CallInEditor="true"))
	void OnTimeOfDayManagerVisibilitySet(bool bVisible);

	UFUNCTION(BlueprintImplementableEvent, Category="Scalability", meta=(CallInEditor="true"))
	void OnViewDistanceQualityChanged();

	UFUNCTION(BlueprintImplementableEvent, meta=(CallInEditor="true"))
	void TEMPHACK_TickTimeOfDay();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable, Category="Sequence", meta=(CallInEditor="true"))
	void UpdateScalabilitySequences();

private:
	void BindScalabilityDelegates();
	void CreatePostProcessMID(UMaterialInterface* NewPostProcessMaterial);
	void LinkWithGameState(bool bUnlink);
	void OnGameStateSet(AGameStateBase* GameState);
	void ProcessDayPhaseChangedDelegates(bool bProcessAll);
	void UnbindScalabilityDelegates();
	void UpdateMaterialParameterCollection();
	void UpdateSkyLightCubeMap();
	void UpdateSun();

	UFUNCTION()
	void OnRep_ServerTodIsVisible();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<USceneComponent> SunRootComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<UDirectionalLightComponent> SunComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<UExponentialHeightFogComponent> ExponentialHeightFogComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<UStaticMeshComponent> SkyDomeComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<USkyAtmosphereComponent> SkyAtmosphereComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<USkyLightComponent> SkyLightComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<UVolumetricCloudComponent> VolumetricCloudComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Export, Category="DayNightCycle", meta=(AllowPrivateAccess="true", EditInline="true"))
	TObjectPtr<UNiagaraComponent> SunFlareComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="DayNightCycle", meta=(AllowPrivateAccess="true"))
	FVector LightDirection;

	UPROPERTY(EditAnywhere, Config, Category="DayNightCycle")
	bool bStartInvisible;

	UPROPERTY(EditDefaultsOnly, Category="DayNightCycle", meta=(ArraySizeEnum="/Script/FortniteGame.EFortDayPhase"))
	FFortDayPhaseData DayPhaseInfo[4];

	UPROPERTY(EditDefaultsOnly, Category="DayNightCycle")
	TObjectPtr<UMaterialParameterCollection> MaterialParameterCollection;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialParameterCollectionInstance> MaterialParameterCollectionInstance;

	UPROPERTY(EditDefaultsOnly, Category="PostProcess")
	TObjectPtr<UMaterialInterface> OutlinePostProcessMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> OutlinePostProcessMID;

	UPROPERTY(EditAnywhere, Category="Sun")
	bool bUseSunAngle;

	UPROPERTY(EditAnywhere, Category="Sun")
	bool bUseSunDivergence;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Interp, Category="Sun", meta=(EditCondition="bUseSunAngle", AllowPrivateAccess="true"))
	float SunAngle;

	UPROPERTY(EditAnywhere, Category="Sun", meta=(EditCondition="bUseSunAngle && bUseSunDivergence"))
	float SunLightHorizonClamp;

	UPROPERTY(EditAnywhere, Category="Skylight")
	bool bUseSkyLightCubeMapBlending;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Interp, Category="Skylight", meta=(AllowPrivateAccess="true"))
	float SkyLightCubeMapBlend;

	UPROPERTY(EditAnywhere, Category="Skylight", meta=(EditCondition="bUseSkyLightCubeMapBlending"))
	TArray<TObjectPtr<UTextureCube>> SkyLightCubeMaps;

	UPROPERTY(ReplicatedUsing=OnRep_ServerTODIsVisible)
	bool bServerTODIsVisible;

	float LastUpdateTimeOfDay;

	EFortDayPhase CurrentDayPhase;

	uint8 bPostProcessMaterialEnabled : 1;

	uint8 bIsLocalTimeOfDayManager : 1;

	uint8 bSkipNight : 1;

	TArray<uint8> UnknownArray_0x740;

	TMap<FObjectKey, FDayNightPhaseChangeSignature> DayPhaseChangedDelegates;

	TArray<FDayNightPhaseChangeSignature> DelegatesQueuedForProcessingDayPhaseChange;

	TArray<FFortTimeOfDayHitCallback> TimeOfDayHitCallbacks;

};
