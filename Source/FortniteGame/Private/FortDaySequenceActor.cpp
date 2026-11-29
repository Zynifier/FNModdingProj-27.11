// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortDaySequenceActor.h"
#include "Net/UnrealNetwork.h"
#include "FortniteGame.h"
#include "FortGameStateBase.h"
#include "FortGameUserSettings.h"
#include "FortKismetLibrary.h"
#include "FortWorldSettings.h"
#include "Athena/FortGameStateAthena.h"
#include "Athena/FortSafeZoneIndicator.h"
#include "Athena/GameStateComponents/FortGameStateComponent_BattleRoyaleGamePhaseLogic.h"
#include "Building/FortVolume.h"
#include "Building/SpatialGameplay/FortSpatialGameplayLibrary.h"
#include "Creative/FortSafeZoneInterface.h"
#include "Missions/FortMissionStormShield.h"
#include "DaySequencePlayer.h"
#include "GameplayVolume.h"
#include "Playspace.h"
#include "NiagaraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/TextureCube.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#if WITH_EDITOR
#include "Editor.h"
#include "LevelEditorViewport.h"
#endif

AFortDaySequenceActor::AFortDaySequenceActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, LightDirection(FVector::ZeroVector)
	, bStartInvisible(false)
	, DayPhaseInfo()
	, bUseSunAngle(true)
	, bUseSunDivergence(true)
	, SunAngle(45.0f)
	, SunLightHorizonClamp(10.0f)
	, bUseSkyLightCubeMapBlending(true)
	, SkyLightCubeMapBlend(1.0f)
	, bServerTODIsVisible(true)
	, LastUpdateTimeOfDay(0.0f)
	, CurrentDayPhase(EFortDayPhase::Morning)
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicatePlayback = true;
	SetRemoteRoleForBackwardsCompat(ROLE_SimulatedProxy);

	static const FName NoCollisionProfileName(TEXT("NoCollision"));

	DayPhaseInfo[(uint8)EFortDayPhase::Morning].StartTime = 3.0f;
	DayPhaseInfo[(uint8)EFortDayPhase::Day].StartTime = 5.0f;
	DayPhaseInfo[(uint8)EFortDayPhase::Evening].StartTime = 19.0f;
	DayPhaseInfo[(uint8)EFortDayPhase::Night].StartTime = 22.0f;

	bPostProcessMaterialEnabled = true;
	bIsLocalTimeOfDayManager = false;
	bSkipNight = false;

	SunRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SunRoot"));
	SunRootComponent->SetupAttachment(RootComponent);

	SunComponent = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	SunComponent->SetupAttachment(SunRootComponent);

	ExponentialHeightFogComponent = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("ExponentialHeightFog"));
	ExponentialHeightFogComponent->SetupAttachment(RootComponent);
	ExponentialHeightFogComponent->bEnableVolumetricFog = true;

	SkyDomeComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyDome"));
	SkyDomeComponent->SetupAttachment(RootComponent);
	SkyDomeComponent->SetCollisionProfileName(NoCollisionProfileName);
	SkyDomeComponent->SetCastShadow(false);
	SkyDomeComponent->bSelectable = false;
	SkyDomeComponent->bReceivesDecals = false;
	SkyDomeComponent->TranslucencySortPriority = -1000;
	SkyDomeComponent->bAllowCullDistanceVolume = false;
	SkyDomeComponent->bVisibleInRayTracing = false;

	SkyAtmosphereComponent = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("SkyAtmosphere"));
	SkyAtmosphereComponent->SetupAttachment(RootComponent);

	SkyLightComponent = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLight"));
	SkyLightComponent->SetupAttachment(RootComponent);
	SkyLightComponent->bRealTimeCapture = true;
	SkyLightComponent->SourceType = SLS_SpecifiedCubemap;
	SkyLightComponent->bLowerHemisphereIsBlack = false;

	VolumetricCloudComponent = CreateDefaultSubobject<UVolumetricCloudComponent>(TEXT("VolumetricCloud"));
	VolumetricCloudComponent->SetupAttachment(RootComponent);

	SunFlareComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("SunFlare"));
	SunFlareComponent->SetupAttachment(RootComponent);
}

bool AFortDaySequenceActor::AddDayPhaseChangedDelegate(const FDayNightPhaseChangeBlueprintEventSignature& Delegate, const bool bMakeInitialCall)
{
	if (!Delegate.IsBound())
	{
		UE_LOG(LogFortDayNight, Error, TEXT("AFortDaySequenceActor::AddDayPhaseChangedDelegate: Delegate is not bound.  Cannot register for day phase change."));
		return false;
	}

	bool bAdded = false;

	FDayNightPhaseChangeSignature DayPhaseChangedDelegate;
	DayPhaseChangedDelegate.AddUnique(Delegate);

	const FObjectKey EventReceiverKey(Delegate.GetUObject());
	if (!DayPhaseChangedDelegates.Find(EventReceiverKey))
	{
		DayPhaseChangedDelegates.Add(EventReceiverKey, DayPhaseChangedDelegate);
		bAdded = true;

		if (bMakeInitialCall)
		{
			DayPhaseChangedDelegate.Broadcast(GetCurrentDayPhase(), GetPreviousDayPhase(), true);
		}
	}

	return bAdded;
}

void AFortDaySequenceActor::BeginPlay()
{
	const bool bOwnedByVolume = GetOwner() && (GetOwner()->IsA<AGameplayVolume>() || GetOwner()->IsA<APlayspace>());

	if (GetLocalRole() == ROLE_Authority && !bOwnedByVolume)
	{
		LinkWithGameState(false);
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		if (MaterialParameterCollection)
		{
			if (UWorld* World = GetWorld())
			{
				MaterialParameterCollectionInstance = World->GetParameterCollectionInstance(MaterialParameterCollection);
			}
		}

		if (bOwnedByVolume || bStartInvisible)
		{
			SetTimeOfDayManagerVisibility(false);
		}
	}

	Super::BeginPlay();

	BindScalabilityDelegates();
}

void AFortDaySequenceActor::BindScalabilityDelegates()
{
	if (UFortGameUserSettings* GameUserSettings = UFortGameUserSettings::Get())
	{
		if (!GameUserSettings->OnViewDistanceQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandleViewDistanceQualityChanged))
		{
			GameUserSettings->OnViewDistanceQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandleViewDistanceQualityChanged);
		}

		if (!GameUserSettings->OnShadowQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandleShadowQualityChanged))
		{
			GameUserSettings->OnShadowQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandleShadowQualityChanged);
		}

		if (!GameUserSettings->OnGlobalIlluminationQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandleGlobalIlluminationQualityChanged))
		{
			GameUserSettings->OnGlobalIlluminationQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandleGlobalIlluminationQualityChanged);
		}

		if (!GameUserSettings->OnReflectionQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandleReflectionQualityChanged))
		{
			GameUserSettings->OnReflectionQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandleReflectionQualityChanged);
		}

		if (!GameUserSettings->OnAntiAliasingQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandleAntiAliasingQualityChanged))
		{
			GameUserSettings->OnAntiAliasingQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandleAntiAliasingQualityChanged);
		}

		if (!GameUserSettings->OnTextureQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandleTextureQualityChanged))
		{
			GameUserSettings->OnTextureQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandleTextureQualityChanged);
		}

		if (!GameUserSettings->OnEffectsQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandleEffectsQualityChanged))
		{
			GameUserSettings->OnEffectsQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandleEffectsQualityChanged);
		}

		if (!GameUserSettings->OnPostProcessQualityChanged.IsAlreadyBound(this, &AFortDaySequenceActor::HandlePostProcessQualityChanged))
		{
			GameUserSettings->OnPostProcessQualityChanged.AddDynamic(this, &AFortDaySequenceActor::HandlePostProcessQualityChanged);
		}
	}
}

void AFortDaySequenceActor::CreatePostProcessMID(UMaterialInterface* NewPostProcessMaterial)
{
	if (IFortTimeOfDayManagerInterface::IsPlayerOutlinesMaterialEnabled())
	{
		UMaterialInstanceDynamic* PreviousPostProcessMID = OutlinePostProcessMID;

		UMaterialInterface* PostProcessMaterial = NewPostProcessMaterial ? NewPostProcessMaterial : OutlinePostProcessMaterial.Get();
		OutlinePostProcessMID = PostProcessMaterial ? UMaterialInstanceDynamic::Create(PostProcessMaterial, this, NAME_None) : nullptr;

		ForEachComponent<UPostProcessComponent>(false, [&PreviousPostProcessMID, this](UPostProcessComponent* PostProcessComponent)
		{
			if (PostProcessComponent)
			{
				if (PreviousPostProcessMID)
				{
					PostProcessComponent->Settings.RemoveBlendable(PreviousPostProcessMID);
				}

				if (OutlinePostProcessMID && bPostProcessMaterialEnabled)
				{
					PostProcessComponent->Settings.AddBlendable(OutlinePostProcessMID, 1.0f);
				}
			}
		});
	}
}

void AFortDaySequenceActor::Destroyed()
{
	UnbindScalabilityDelegates();

	Super::Destroyed();
}

void AFortDaySequenceActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindScalabilityDelegates();

	if (GetLocalRole() == ROLE_Authority)
	{
		LinkWithGameState(true);

		if (UWorld* World = GetWorld())
		{
			World->GameStateSetEvent.RemoveAll(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AFortDaySequenceActor::FastForwardToTime(float FastForwardTimeOfDay, float FastForwardSpeed, float RestoreSpeed)
{
}

void AFortDaySequenceActor::FastForwardToTime_ByDuration(float FastForwardTimeOfDay, float FastForwardDuration, float RestoreSpeed)
{
}

void AFortDaySequenceActor::ForceResetTimeOfDaySpeed()
{
}

void AFortDaySequenceActor::ForceTimeStarted()
{
}

EFortDayPhase AFortDaySequenceActor::GetCurrentDayPhase() const
{
	return CurrentDayPhase;
}

float AFortDaySequenceActor::GetDefaultTimeOfDaySpeed() const
{
	if (const UClass* Class = GetClass())
	{
		if (const AFortDaySequenceActor* DefaultDaySequenceActor = Class->GetDefaultObject<AFortDaySequenceActor>())
		{
			return DefaultDaySequenceActor->GetDayLength() / DefaultDaySequenceActor->GetTimePerCycle();
		}
	}

	return 1.0f;
}

UDirectionalLightComponent* AFortDaySequenceActor::GetDirectionalLightComponent() const
{
	return SunComponent;
}

#if WITH_EDITOR
FTimeOfDayEditorViewSettings AFortDaySequenceActor::GetEditorViewSettings() const
{
	FTimeOfDayEditorViewSettings EditorViewSettings;
	EditorViewSettings.CurrentTimeOfDayEditing = EFortDayPhase::Day;
	EditorViewSettings.CurrentTimeOfDayEditingInHours = 13.0f;
	EditorViewSettings.bUseSpecificTimeOfDayEditing = false;
	EditorViewSettings.SpecificTimeOfDayEditing = 6.0f;
	EditorViewSettings.SpecificTimeOfDayEditingString = TEXT("06:00");
	EditorViewSettings.bPIEWithTimeFrozen = false;
	EditorViewSettings.bUseOverrideLightAngle = false;
	EditorViewSettings.OverrideLightAngle = FRotator(238.0f, -30.0f, 0.0f);
	return EditorViewSettings;
}
#endif

float AFortDaySequenceActor::GetFloatHoursUntilDayPhase(EFortDayPhase DayPhase) const
{
	const float CurrentTimeOfDay = GetTimeOfDay();
	const float DayPhaseTime = GetTimePhaseBegins(DayPhase);

	if (CurrentTimeOfDay > DayPhaseTime)
	{
		return (24.0f - CurrentTimeOfDay) + DayPhaseTime;
	}

	return DayPhaseTime - CurrentTimeOfDay;
}

UExponentialHeightFogComponent* AFortDaySequenceActor::GetHeightFogComponent() const
{
	return ExponentialHeightFogComponent;
}

UMaterialParameterCollection* AFortDaySequenceActor::GetMaterialParameterCollection() const
{
	return MaterialParameterCollection;
}

UMaterialInstanceDynamic* AFortDaySequenceActor::GetPostProcessMaterial() const
{
	return OutlinePostProcessMID;
}

UStaticMeshComponent* AFortDaySequenceActor::GetSkyDomeMeshComponent() const
{
	return SkyDomeComponent;
}

USkyLightComponent* AFortDaySequenceActor::GetSkyLightComponent() const
{
	return SkyLightComponent;
}

float AFortDaySequenceActor::GetTimeAtMiddleOfDayPhase(EFortDayPhase DayPhase) const
{
	if ((uint8)DayPhase >= (uint8)EFortDayPhase::NumPhases)
	{
		UE_LOG(LogFortDayNight, Warning, TEXT("Invalid day phase in AFortDaySequenceActor::GetTimeMidFullPhase"));
		return 0.0f;
	}

	const float DayPhaseStartTime = DayPhaseInfo[(uint8)DayPhase].StartTime;
	const int32 NextDayPhaseIndex = ((uint8)DayPhase + 1) % (uint8)EFortDayPhase::NumPhases;

	float MiddleOfDayPhase = (DayPhaseInfo[NextDayPhaseIndex].StartTime + DayPhaseStartTime) * 0.5f;
	if (DayPhaseStartTime > DayPhaseInfo[NextDayPhaseIndex].StartTime)
	{
		MiddleOfDayPhase -= 12.0f;
	}

	return MiddleOfDayPhase;
}

float AFortDaySequenceActor::GetTimeOfDay() const
{
	return ADaySequenceActor::GetTimeOfDay();
}

float AFortDaySequenceActor::GetTimeOfDaySpeed() const
{
	if (IsPaused())
	{
		return 0.0f;
	}

	return GetDayLength() / GetTimePerCycle();
}

float AFortDaySequenceActor::GetTimePerCycle() const
{
	return ADaySequenceActor::GetTimePerCycle();
}

float AFortDaySequenceActor::GetTimePhaseBegins(EFortDayPhase DayPhase) const
{
	if ((uint8)DayPhase >= (uint8)EFortDayPhase::NumPhases)
	{
		return 0.0f;
	}

	return DayPhaseInfo[(uint8)DayPhase].StartTime;
}

UFortTimeOfDayWeatherComponent* AFortDaySequenceActor::GetWeatherComponent() const
{
	return nullptr;
}

void AFortDaySequenceActor::HandleAntiAliasingQualityChanged()
{
	OnAntiAliasingQualityChanged();
}

void AFortDaySequenceActor::HandleEffectsQualityChanged()
{
	OnEffectsQualityChanged();
}

void AFortDaySequenceActor::HandleGlobalIlluminationQualityChanged()
{
	OnGlobalIlluminationQualityChanged();
}

void AFortDaySequenceActor::HandlePostProcessQualityChanged()
{
	OnPostProcessQualityChanged();
}

void AFortDaySequenceActor::HandleReflectionQualityChanged()
{
	OnReflectionQualityChanged();
}

void AFortDaySequenceActor::HandleShadowQualityChanged()
{
	OnShadowQualityChanged();
}

void AFortDaySequenceActor::HandleTextureQualityChanged()
{
	OnTextureQualityChanged();
}

void AFortDaySequenceActor::HandleViewDistanceQualityChanged()
{
	OnViewDistanceQualityChanged();
}

void AFortDaySequenceActor::InitializeRootSequence()
{
	Super::InitializeRootSequence();

	if (RootSequence)
	{
		for (const TPair<FName, FDaySequenceAssetData>& ScalabilitySequence : ScalabilitySequences)
		{
			InitializeDaySequence(ScalabilitySequence.Key, ScalabilitySequence.Value);
		}
	}
}

bool AFortDaySequenceActor::IsLocalTimeOfDayManager() const
{
	return bIsLocalTimeOfDayManager;
}

bool AFortDaySequenceActor::IsPostProcessMaterialEnabled() const
{
	return bPostProcessMaterialEnabled;
}

#if WITH_EDITOR
bool AFortDaySequenceActor::IsSelectable() const
{
	UWorld* World = GetWorld();
	if (World && World->IsPlayInEditor())
	{
		return true;
	}

	AWorldSettings* WorldSettings = GetWorldSettings();
	if (WorldSettings && WorldSettings->IsA<AFortWorldSettings>())
	{
		return static_cast<AFortWorldSettings*>(WorldSettings)->bEditableTimeOfDayManager;
	}

	return Super::IsSelectable();
}
#endif

bool AFortDaySequenceActor::IsSkipNightEnabled() const
{
	return bSkipNight;
}

bool AFortDaySequenceActor::IsVisible() const
{
	return !IsHidden();
}

void AFortDaySequenceActor::LinkWithGameState(bool bUnlink)
{
	if (GetLocalRole() == ROLE_Authority)
	{
		if (UWorld* World = GetWorld())
		{
			if (AFortGameStateBase* FortGameState = World->GetGameState<AFortGameStateBase>())
			{
				if (bUnlink)
				{
					if (FortGameState->GetTimeOfDayManager().GetInterface() == this)
					{
						UE_LOG(LogFortDayNight, Log, TEXT("AFortDaySequenceActor %s is clearing itself as the day phase handler for the GameState on World %s."), *GetName(), *GetNameSafe(GetWorld()));
						FortGameState->SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface>());
					}
				}
				else
				{
					UE_LOG(LogFortDayNight, Log, TEXT("AFortDaySequenceActor %s is setting itself as the day phase handler for the GameState on World %s."), *GetName(), *GetNameSafe(GetWorld()));
					FortGameState->SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface>(this));
				}
			}
			else if (!World->GetGameState())
			{
				UE_LOG(LogFortDayNight, Warning, TEXT("AFortDaySequenceActor %s found NULL game state when attempting to get GameState from World %s."), *GetName(), *GetNameSafe(GetWorld()));
				World->GameStateSetEvent.AddUObject(this, &AFortDaySequenceActor::OnGameStateSet);
			}
		}
		else
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("Day phase actor %s has no world when attempting (and failing) to notify its game state."), *GetName());
		}
	}
	else
	{
		UE_LOG(LogFortDayNight, Log, TEXT("Not setting day phase handler into game state on non-authority machine.  World %s Day Phase Actor %s"), *GetNameSafe(GetWorld()), *GetName());
	}
}

void AFortDaySequenceActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (UWorld* World = GetWorld())
	{
		if (!World->IsGameWorld())
		{
			if (MaterialParameterCollection)
			{
				MaterialParameterCollectionInstance = World->GetParameterCollectionInstance(MaterialParameterCollection);
			}

			UpdateSun();
			UpdateSkyLightCubeMap();
			UpdateMaterialParameterCollection();
			TEMPHACK_TickTimeOfDay();
		}
	}
}

void AFortDaySequenceActor::OnGameStateSet(AGameStateBase* GameState)
{
	LinkWithGameState(false);

	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.RemoveAll(this);
	}
}

void AFortDaySequenceActor::OnRep_ServerTodIsVisible()
{
	const FString VisibleString = bServerTODIsVisible ? TEXT("true") : TEXT("false");
	UE_LOG(LogFortDayNight, Log, TEXT("Setting client actor to visibility state (%s) from server rep notify"), *VisibleString);

	SetTimeOfDayManagerVisibility(bServerTODIsVisible);
}

bool AFortDaySequenceActor::OverridePostProcessMaterial(UMaterialInterface* NewPostProcessMaterial)
{
	if (!NewPostProcessMaterial)
	{
		return false;
	}

	if (OutlinePostProcessMID && OutlinePostProcessMID->IsChildOf(NewPostProcessMaterial))
	{
		return false;
	}

	CreatePostProcessMID(NewPostProcessMaterial);
	return true;
}

#if WITH_EDITOR
void AFortDaySequenceActor::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property && PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(AFortDaySequenceActor, OutlinePostProcessMaterial))
	{
		CreatePostProcessMID(nullptr);
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void AFortDaySequenceActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	CreatePostProcessMID(nullptr);

	OnTimeOfDayManagerVisibilitySet(IsVisible());
}

void AFortDaySequenceActor::PostInitProperties()
{
	Super::PostInitProperties();

	if (!IsTemplate())
	{
		BindScalabilityDelegates();
	}
}

void AFortDaySequenceActor::ProcessDayPhaseChangedDelegates(bool bProcessAll)
{
	if (DelegatesQueuedForProcessingDayPhaseChange.Num() != 0)
	{
		const double StartTime = FPlatformTime::Seconds();
		const EFortDayPhase PreviousDayPhase = GetPreviousDayPhase();

		int32 NumProcessed = 0;
		for (FDayNightPhaseChangeSignature& DayPhaseChangedDelegate : DelegatesQueuedForProcessingDayPhaseChange)
		{
			DayPhaseChangedDelegate.Broadcast(CurrentDayPhase, PreviousDayPhase, false);
			++NumProcessed;

			if (!bProcessAll)
			{
				if (FPlatformTime::Seconds() - StartTime >= GTimeAllowedToProcessDayPhaseChangeEventsPerFrame)
				{
					break;
				}
			}
		}

		DelegatesQueuedForProcessingDayPhaseChange.RemoveAt(0, NumProcessed, false);
	}
}

void AFortDaySequenceActor::RegisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature)
{
}

FGuid AFortDaySequenceActor::RegisterPhaseHitCallback(FScriptDelegate Callback, EFortDayPhase DayPhase, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio)
{
	return RegisterTimeHitCallback(Callback, GetTimePhaseBegins(DayPhase), bRecurring, bBlockTriggeringThisCycle, Prio);
}

FGuid AFortDaySequenceActor::RegisterTimeHitCallback(FScriptDelegate Callback, float InTimeOfDay, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio)
{
	const FGuid NewHandle = FGuid::NewGuid();

	FFortTimeOfDayHitCallback& NewTimeOfDayHitCallback = TimeOfDayHitCallbacks.AddDefaulted_GetRef();
	NewTimeOfDayHitCallback.Callback = Callback;
	NewTimeOfDayHitCallback.TimeOfDay = InTimeOfDay;
	NewTimeOfDayHitCallback.bRecurring = bRecurring;
	NewTimeOfDayHitCallback.bBlockTriggeringThisCycle = bBlockTriggeringThisCycle;
	NewTimeOfDayHitCallback.Handle = NewHandle;
	NewTimeOfDayHitCallback.Prio = Prio;

	TimeOfDayHitCallbacks.Sort([](const FFortTimeOfDayHitCallback& A, const FFortTimeOfDayHitCallback& B)
	{
		return A.Prio < B.Prio;
	});

	return NewHandle;
}

bool AFortDaySequenceActor::RemoveDayPhaseChangedDelegate(UObject* EventReceiver)
{
	DayPhaseChangedDelegates.Remove(FObjectKey(EventReceiver));
	return true;
}

void AFortDaySequenceActor::SequencePlayerUpdated(float CurrentTime, float PreviousTime)
{
	Super::SequencePlayerUpdated(CurrentTime, PreviousTime);

	UpdateSun();
	UpdateMaterialParameterCollection();
	UpdateSkyLightCubeMap();
	TEMPHACK_TickTimeOfDay();

	UWorld* World = GetWorld();
	if (World && World->IsGameWorld())
	{
		const EFortDayPhase PreviousDayPhase = CurrentDayPhase;
		CurrentDayPhase = CalculateDayPhase();

		if (bSkipNight && CurrentDayPhase == EFortDayPhase::Night)
		{
			SetTimeOfDay(GetTimePhaseBegins(EFortDayPhase::Morning));
			CurrentDayPhase = CalculateDayPhase();
		}

		if (CurrentDayPhase != PreviousDayPhase && DayPhaseChangedDelegates.Num() > 0)
		{
			if (DelegatesQueuedForProcessingDayPhaseChange.Num() > 0)
			{
				UE_LOG(LogFortDayNight, Warning, TEXT("AFortDaySequenceActor::SequencePlayerUpdated: %d delegates queued from last day phase change have not been handled.  Forcing them all to be handled now."), DelegatesQueuedForProcessingDayPhaseChange.Num());
				ProcessDayPhaseChangedDelegates(true);
			}

			for (const TPair<FObjectKey, FDayNightPhaseChangeSignature>& DayPhaseChangedDelegate : DayPhaseChangedDelegates)
			{
				DelegatesQueuedForProcessingDayPhaseChange.Add(DayPhaseChangedDelegate.Value);
			}
		}

		if (CurrentTime < LastUpdateTimeOfDay)
		{
			for (FFortTimeOfDayHitCallback& TimeOfDayHitCallback : TimeOfDayHitCallbacks)
			{
				TimeOfDayHitCallback.bBlockTriggeringThisCycle = false;
			}
		}

		for (int32 CallbackIndex = 0; CallbackIndex < TimeOfDayHitCallbacks.Num(); ++CallbackIndex)
		{
			FFortTimeOfDayHitCallback& TimeOfDayHitCallback = TimeOfDayHitCallbacks[CallbackIndex];
			if (!TimeOfDayHitCallback.bBlockTriggeringThisCycle && TimeOfDayHitCallback.TimeOfDay >= 0.0f && TimeOfDayHitCallback.TimeOfDay <= CurrentTime)
			{
				TimeOfDayHitCallback.bBlockTriggeringThisCycle = true;

				if (TimeOfDayHitCallback.Callback.IsBound())
				{
					TimeOfDayHitCallback.Callback.ProcessDelegate<UObject>(nullptr);
				}

				if (!TimeOfDayHitCallback.bRecurring || !TimeOfDayHitCallback.Callback.IsBound())
				{
					TimeOfDayHitCallbacks.RemoveAt(CallbackIndex--);
				}
			}
		}

		ProcessDayPhaseChangedDelegates(false);

		LastUpdateTimeOfDay = CurrentTime;
	}
}

void AFortDaySequenceActor::SetActorHiddenInGame(bool bNewHidden)
{
	Super::SetActorHiddenInGame(bNewHidden);

	TArray<USceneComponent*> SceneComponents;
	GetComponents(SceneComponents);

	for (USceneComponent* SceneComponent : SceneComponents)
	{
		if (SceneComponent)
		{
			SceneComponent->SetVisibility(!bNewHidden);
		}
	}
}

#if WITH_EDITOR
void AFortDaySequenceActor::SetEditorViewSettings(const FTimeOfDayEditorViewSettings& InSettings)
{
}

void AFortDaySequenceActor::SetEditorWeatherSettings(const FTimeOfDayEditorWeatherSettings& InSettings)
{
}
#endif

void AFortDaySequenceActor::SetIsLocalTimeOfDayManager(bool bIsLocal)
{
	bIsLocalTimeOfDayManager = bIsLocal;

	if (SequencePlayer)
	{
		SequencePlayer->SetIgnorePlaybackReplication(bIsLocal);
	}
}

void AFortDaySequenceActor::SetPostProcessMaterialEnabled(bool bEnabled)
{
	if (IFortTimeOfDayManagerInterface::IsPlayerOutlinesMaterialEnabled())
	{
		bPostProcessMaterialEnabled = bEnabled;

		if (OutlinePostProcessMID)
		{
			ForEachComponent<UPostProcessComponent>(false, [this](UPostProcessComponent* PostProcessComponent)
			{
				if (PostProcessComponent)
				{
					if (bPostProcessMaterialEnabled)
					{
						PostProcessComponent->Settings.AddBlendable(OutlinePostProcessMID, 1.0f);
					}
					else
					{
						PostProcessComponent->Settings.RemoveBlendable(OutlinePostProcessMID);
					}
				}
			});
		}
	}
}

void AFortDaySequenceActor::SetSkipNight(bool bInSkipNight)
{
	bSkipNight = bInSkipNight;
}

bool AFortDaySequenceActor::SetTimeOfDay(const float InTimeOfDay)
{
	return ADaySequenceActor::SetTimeOfDay(InTimeOfDay);
}

void AFortDaySequenceActor::SetTimeOfDayHitCallbacks(const TArray<FFortTimeOfDayHitCallback>& Callbacks)
{
	TimeOfDayHitCallbacks.Append(Callbacks);

	for (int32 CallbackIndex = 0; CallbackIndex < TimeOfDayHitCallbacks.Num(); ++CallbackIndex)
	{
		FFortTimeOfDayHitCallback& TimeOfDayHitCallback = TimeOfDayHitCallbacks[CallbackIndex];
		if (TimeOfDayHitCallback.TimeOfDay == -1.0f && TimeOfDayHitCallback.DayPhase < EFortDayPhase::NumPhases)
		{
			TimeOfDayHitCallback.TimeOfDay = GetTimePhaseBegins(TimeOfDayHitCallback.DayPhase);
		}
	}

	TimeOfDayHitCallbacks.Sort([](const FFortTimeOfDayHitCallback& A, const FFortTimeOfDayHitCallback& B)
	{
		return A.Prio < B.Prio;
	});
}

void AFortDaySequenceActor::SetTimeOfDayManagerVisibility(const bool bVisible)
{
	SetActorHiddenInGame(!bVisible);

	ForEachComponent<UPostProcessComponent>(false, [&bVisible](UPostProcessComponent* PostProcessComponent)
	{
		PostProcessComponent->SetVisibility(bVisible);
		PostProcessComponent->bEnabled = bVisible;
	});

	if (bVisible)
	{
		UpdateLighting(0.0f);
	}

	OnTimeOfDayManagerVisibilitySet(bVisible);
}

bool AFortDaySequenceActor::SetTimeOfDaySpeed(const float InTimeOfDaySpeed)
{
	if (InTimeOfDaySpeed < 0.0f)
	{
		return false;
	}

	if (InTimeOfDaySpeed == 0.0f)
	{
		Pause();
	}
	else
	{
		Multicast_SetTimePerCycle(GetDayLength() / InTimeOfDaySpeed);
		Play();
	}

	return true;
}

bool AFortDaySequenceActor::SetTimeOfDaySpeedFactor(const float NewTimeOfDaySpeedFactor, const bool bForceSet)
{
	return SetTimeOfDaySpeed(GetDefaultTimeOfDaySpeed() * NewTimeOfDaySpeedFactor);
}

#if WITH_EDITOR
void AFortDaySequenceActor::SetVisibleInEditor(bool bVisible)
{
	SetTimeOfDayManagerVisibility(bVisible);
	SetIsTemporarilyHiddenInEditor(!bVisible);
	bHiddenEdLevel = !bVisible;
}
#endif

void AFortDaySequenceActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateSun();
	UpdateMaterialParameterCollection();
	UpdateSkyLightCubeMap();
	TEMPHACK_TickTimeOfDay();
}

void AFortDaySequenceActor::UnbindScalabilityDelegates()
{
	if (UFortGameUserSettings* GameUserSettings = UFortGameUserSettings::Get())
	{
		GameUserSettings->OnViewDistanceQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandleViewDistanceQualityChanged);
		GameUserSettings->OnShadowQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandleShadowQualityChanged);
		GameUserSettings->OnGlobalIlluminationQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandleGlobalIlluminationQualityChanged);
		GameUserSettings->OnReflectionQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandleReflectionQualityChanged);
		GameUserSettings->OnAntiAliasingQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandleAntiAliasingQualityChanged);
		GameUserSettings->OnTextureQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandleTextureQualityChanged);
		GameUserSettings->OnEffectsQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandleEffectsQualityChanged);
		GameUserSettings->OnPostProcessQualityChanged.RemoveDynamic(this, &AFortDaySequenceActor::HandlePostProcessQualityChanged);
	}
}

void AFortDaySequenceActor::UnregisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature)
{
}

#if WITH_EDITOR
void AFortDaySequenceActor::UpdateHiddenEditorViews()
{
	if (GEditor)
	{
		uint64 NewHiddenEditorViews = 0;

		const int32 NumLevelViewportClients = GEditor->GetLevelViewportClients().Num();
		for (int32 ViewIndex = 0; ViewIndex < NumLevelViewportClients; ++ViewIndex)
		{
			FLevelEditorViewportClient* LevelViewportClient = GEditor->GetLevelViewportClients()[ViewIndex];
			if (LevelViewportClient && !LevelViewportClient->IsPerspective())
			{
				NewHiddenEditorViews |= 1ull << ViewIndex;
			}
		}

		if (HiddenEditorViews != NewHiddenEditorViews)
		{
			HiddenEditorViews = NewHiddenEditorViews;
			MarkComponentsRenderStateDirty();
		}
	}
}
#endif

void AFortDaySequenceActor::UpdateLighting(float DeltaSeconds)
{
}

void AFortDaySequenceActor::UpdateMaterialParameterCollection()
{
	if (MaterialParameterCollectionInstance && IsVisible())
	{
		if (UWorld* World = GetWorld())
		{
			static const FName RealGameTimeName(TEXT("RealGameTime"));
			MaterialParameterCollectionInstance->SetScalarParameterValue(RealGameTimeName, (float)World->GetRealTimeSeconds());

			if (SunComponent)
			{
				static const FName SunLightColorName(TEXT("SunLightColor"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(SunLightColorName, SunComponent->GetLightColor());

				static const FName SunlightYTransformVectorName(TEXT("SunlightYTransformVector"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(SunlightYTransformVectorName, FLinearColor(SunComponent->GetRightVector()));

				static const FName SunlightZTransformVectorName(TEXT("SunlightZTransformVector"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(SunlightZTransformVectorName, FLinearColor(SunComponent->GetUpVector()));

				static const FName SunlightDirectionalVectorName(TEXT("SunlightDirectionalVector"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(SunlightDirectionalVectorName, FLinearColor(-SunComponent->GetForwardVector()));

				static const FName SunAndMoonModelDirectionalVectorName(TEXT("SunAndMoonModelDirectionalVector"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(SunAndMoonModelDirectionalVectorName, FLinearColor(-SunComponent->GetForwardVector()));
			}

			if (ExponentialHeightFogComponent)
			{
				static const FName FogColorName(TEXT("FogColor"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(FogColorName, ExponentialHeightFogComponent->FogInscatteringLuminance);

				static const FName FogDirectionalInscatteringColorName(TEXT("FogDirectionalInscatteringColor"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(FogDirectionalInscatteringColorName, ExponentialHeightFogComponent->DirectionalInscatteringLuminance);
			}

			static const FName SkyAtmosphereLightDirectionName(TEXT("SkyAtmosphereLightDirection"));
			MaterialParameterCollectionInstance->SetVectorParameterValue(SkyAtmosphereLightDirectionName, FLinearColor(LightDirection));

			AFortGameStateAthena* GameStateAthena = World->GetGameState<AFortGameStateAthena>();
			UFortGameStateComponent_BattleRoyaleGamePhaseLogic* GamePhaseLogic = UFortGameStateComponent_BattleRoyaleGamePhaseLogic::Get(World);
			if (GameStateAthena && GamePhaseLogic)
			{
				FVector SafeZoneCenter = FVector::ZeroVector;
				float SafeZoneRadius = UE_MAX_FLT;

				IFortSafeZoneInterface* SafeZoneInterface = nullptr;
				IFortSafeZoneInterface* GamePhaseSafeZoneInterface = GamePhaseLogic;

				const EFortSafeZoneState GamePhaseSafeZoneState = GamePhaseSafeZoneInterface->GetSafeZoneState();
				if (GamePhaseSafeZoneState == EFortSafeZoneState::Holding || GamePhaseSafeZoneState == EFortSafeZoneState::Shrinking)
				{
					SafeZoneInterface = GamePhaseSafeZoneInterface;
				}

				if (GamePhaseSafeZoneState != EFortSafeZoneState::Shrinking)
				{
					APlayerController* PlayerController = World->GetFirstPlayerController();
					if (PlayerController && PlayerController->PlayerState)
					{
						if (APawn* Pawn = PlayerController->GetPawn())
						{
							TArray<AFortMissionStormShield*> StormShields;

							if (GameStateAthena->IsSpatialGameplayExperience())
							{
								if (IFortSpatialGameplayInterface* SpatialGameplayInterface = UFortSpatialGameplayLibrary::GetSpatialGameplayInterfaceForPlayerState(PlayerController->PlayerState))
								{
									AFortVolume* Volume = AFortVolume::GetVolumeFromSpatialGameplayInterface(SpatialGameplayInterface);
									if (Volume && Volume->StormShields.Num() > 0)
									{
										StormShields.Append(Volume->StormShields);
									}
								}
							}

							if (GameStateAthena->StormShields.Num() > 0)
							{
								StormShields.Append(GameStateAthena->StormShields);
							}

							if (StormShields.Num() > 0)
							{
								if (StormShields.Num() == 1 && StormShields[0] && IsValid(StormShields[0]))
								{
									const EFortSafeZoneState StormShieldState = StormShields[0]->GetSafeZoneState();
									if (StormShieldState == EFortSafeZoneState::Holding || StormShieldState == EFortSafeZoneState::Shrinking)
									{
										SafeZoneInterface = StormShields[0];
									}
								}
								else
								{
									TArray<AFortMissionStormShield*> ContainingStormShields;

									for (AFortMissionStormShield* StormShield : StormShields)
									{
										if (StormShield && IsValid(StormShield))
										{
											const EFortSafeZoneState StormShieldState = StormShield->GetSafeZoneState();
											if (StormShieldState == EFortSafeZoneState::Holding || StormShieldState == EFortSafeZoneState::Shrinking)
											{
												const float StormShieldRadiusSquared = FMath::Square(StormShield->GetSafeZoneRadius());
												const FVector StormShieldCenter = StormShield->GetSafeZoneCenter();
												if (FVector::DistSquared2D(StormShieldCenter, Pawn->GetActorLocation()) <= StormShieldRadiusSquared)
												{
													ContainingStormShields.Add(StormShield);
												}
											}
										}
									}

									if (ContainingStormShields.Num() <= 0)
									{
										SafeZoneInterface = nullptr;
										SafeZoneCenter = Pawn->GetActorLocation();
									}
									else if (ContainingStormShields.Num() == 1)
									{
										SafeZoneInterface = ContainingStormShields[0];
									}
									else
									{
										SafeZoneInterface = nullptr;
									}
								}
							}
						}
					}
				}

				if (SafeZoneInterface)
				{
					SafeZoneCenter = SafeZoneInterface->GetSafeZoneCenter();
					SafeZoneRadius = SafeZoneInterface->GetSafeZoneRadius();
				}

				static const FName AthenaSafeZoneCenterName(TEXT("AthenaSafeZoneCenter"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(AthenaSafeZoneCenterName, FLinearColor(SafeZoneCenter));

				static const FName AthenaSafeZoneRadiusName(TEXT("AthenaSafeZoneRadius"));
				MaterialParameterCollectionInstance->SetScalarParameterValue(AthenaSafeZoneRadiusName, SafeZoneRadius);

				IFortSafeZoneInterface* TimeRemainingSafeZoneInterface = SafeZoneInterface ? SafeZoneInterface : GamePhaseSafeZoneInterface;
				int32 TimeRemaining = FMath::FloorToInt(TimeRemainingSafeZoneInterface->GetSafeZoneGamePhaseStepTimeRemaining());
				const int32 Hours = TimeRemaining / 3600;
				TimeRemaining %= 3600;
				const int32 Minutes = TimeRemaining / 60;
				const int32 Seconds = TimeRemaining % 60;

				static const FName AthenaSafeZoneGamePhaseStepTimeRemainingName(TEXT("AthenaSafeZoneGamePhaseStepTimeRemaining"));
				MaterialParameterCollectionInstance->SetVectorParameterValue(AthenaSafeZoneGamePhaseStepTimeRemainingName, FLinearColor(FVector((double)Hours, (double)Minutes, (double)Seconds)));
			}
		}
	}
}

void AFortDaySequenceActor::UpdateRootSequence()
{
	Super::UpdateRootSequence();

	UpdateScalabilitySequences();
}

void AFortDaySequenceActor::UpdateSkyLightCubeMap()
{
	if (bUseSkyLightCubeMapBlending && SkyLightCubeMaps.Num() != 0 && SkyLightComponent)
	{
		const float BlendFraction = FMath::Fractional(SkyLightCubeMapBlend);

		const int32 SourceCubeMapIndex = FMath::FloorToInt(SkyLightCubeMapBlend) % SkyLightCubeMaps.Num();
		if (!SkyLightCubeMaps.IsValidIndex(SourceCubeMapIndex))
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("AFortDaySequenceActor::UpdateSkyLightCubeMap encountered an invalid source cube map index of %d"), SourceCubeMapIndex);
			return;
		}

		UTextureCube* SourceCubeMap = SkyLightCubeMaps[SourceCubeMapIndex];
		if (!SourceCubeMap)
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("AFortDaySequenceActor::UpdateSkyLightCubeMap encountered an invalid source cube map at index %d"), SourceCubeMapIndex);
			return;
		}

		const int32 DestinationCubeMapIndex = (SourceCubeMapIndex + 1) % SkyLightCubeMaps.Num();
		if (!SkyLightCubeMaps.IsValidIndex(DestinationCubeMapIndex))
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("AFortDaySequenceActor::UpdateSkyLightCubeMap encountered an invalid destination cube map index of %d"), DestinationCubeMapIndex);
			return;
		}

		UTextureCube* DestinationCubeMap = SkyLightCubeMaps[DestinationCubeMapIndex];
		if (!DestinationCubeMap)
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("AFortDaySequenceActor::UpdateSkyLightCubeMap encountered an invalid destination cube map at index %d"), DestinationCubeMapIndex);
			return;
		}

		SkyLightComponent->SetCubemap(SourceCubeMap);

		if (BlendFraction == 0.0f)
		{
			SkyLightComponent->SetCubemapBlend(SourceCubeMap, SourceCubeMap, 0.0f);
		}
		else
		{
			SkyLightComponent->SetCubemapBlend(SourceCubeMap, DestinationCubeMap, BlendFraction);
		}
	}
}

void AFortDaySequenceActor::UpdateSun()
{
	if (bUseSunAngle && SunComponent)
	{
		if (bUseSunDivergence)
		{
			const float ClampedSunAngle = FMath::Clamp(SunAngle, SunLightHorizonClamp, 180.0f - SunLightHorizonClamp);
			SunComponent->SetRelativeRotation(FRotator(-ClampedSunAngle, 0.0f, 0.0f));
		}
		else
		{
			SunComponent->SetRelativeRotation(FRotator(-SunAngle, 0.0f, 0.0f));
		}

		if (SunRootComponent && SkyAtmosphereComponent)
		{
			const FQuat SunQuat = SunRootComponent->GetComponentQuat() * FRotator(-SunAngle, 0.0f, 0.0f).Quaternion();
			LightDirection = -SunQuat.GetForwardVector();
			SkyAtmosphereComponent->OverrideAtmosphereLightDirection(0, LightDirection);
		}

		if (SunFlareComponent)
		{
			FVector CameraLocation = FVector::ZeroVector;
			if (UFortKismetLibrary::InEditor(this))
			{
				FRotator CameraRotation;
				UFortKismetLibrary::GetLevelViewportCameraInfo(this, CameraLocation, CameraRotation);
			}
			else if (APlayerCameraManager* PlayerCameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0))
			{
				CameraLocation = PlayerCameraManager->GetCameraLocation();
			}

			const FVector SunFlareDirection = (LightDirection * 1.0e10f - CameraLocation).GetSafeNormal();
			const FVector SunFlareLocation = CameraLocation + SunFlareDirection * 1100000.0f;
			SunFlareComponent->SetWorldLocationAndRotation(SunFlareLocation, (-LightDirection).Rotation());
		}
	}
}

void AFortDaySequenceActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DISABLE_REPLICATED_PROPERTY_FAST(AActor, bHidden);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(AFortDaySequenceActor, bServerTODIsVisible, Params);
}
