// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortTimeOfDayManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/FortTimeOfDayWeatherComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "DataDrivenCVars/DataDrivenCVars.h"
#include "Components/GameFrameworkComponentManager.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/TextureCube.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Net/UnrealNetwork.h"
#include "Particles/ParticleSystemComponent.h"
#include "TimerManager.h"
#include "UObject/UObjectGlobals.h"
#include "AI/FortThreatVisualsManager.h"
#include "FortGameStateBase.h"
#include "FortGameStateZone.h"
#include "Sound/FortFeedbackManager.h"
#include "FortWorldSettings.h"
#include "FortniteGame.h"
#include "GameplayVolume.h"
#include "Playspace.h"
#include "TimeOfDay/FortDayPhaseInfoOverride.h"
#include "Kismet/KismetMathLibrary.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Player/FortPlayerController.h"
#include "Athena/FortGameStateAthena.h"
#include "Athena/FortPlayerStateAthena.h"
#include "Athena/GameStateComponents/FortGameStateComponent_BattleRoyaleGamePhaseLogic.h"
#include "Creative/FortSafeZoneInterface.h"
#include "Building/FortVolume.h"
#include "Missions/FortMissionStormShield.h"
#include "Missions/FortMissionManager.h"
#include "Missions/MissionTypes.h"
#include "FortVolumeTimeOfDayComponent.h"
#include "UObject/UObjectHash.h"
#include "Algo/Sort.h"
#include "FortGameState.h"
#include "TimeOfDayInhibitorInterface.h"
#if WITH_EDITOR
#include "Editor.h"
#include "EditorViewportClient.h"
#endif

static bool bTODOverrideSetHiddenInGame = true;
static FAutoConsoleVariableRef CVarTODOverrideSetHiddenInGame(
	TEXT("Fort.TODOverrideSetHiddenInGame"),
	bTODOverrideSetHiddenInGame,
	TEXT("Should we override SetHiddenInGame to propagate visibility state to children components"),
	ECVF_Default);

static bool bPerformOnDayPhaseChangeEventTimeSlicing = true;
static FAutoConsoleVariableRef CVarPerformOnDayPhaseChangeEventTimeSlicing(
	TEXT("TimeOfDayManager.PerformOnDayPhaseChangeEventTimeSlicing"),
	bPerformOnDayPhaseChangeEventTimeSlicing,
	TEXT("Allow time slicing of when a day phase change event is broadcast to avoid hitches.  This means some actors will respond over the course of multiple frames."),
	ECVF_Default);

static TAutoConsoleVariable<float> CVarTODDirectionalLightUpdateRate(
	TEXT("Fort.TODDirectionalLightUpdateRate"),
	0.0f,
	TEXT("When >0, the directional light in the ToD manager is updated at the specified interval"),
	static_cast<EConsoleVariableFlags>(0x40));

static TAutoConsoleVariable<float> CVarTODDirectionalLightInterpSpeed(
	TEXT("Fort.TODDirectionalLightInterpSpeed"),
	0.0f,
	TEXT("When TODDirectionalLightUpdateRate >0, this is the speed of interpolation to the target rotation. If 0, the interp speed is instant."),
	static_cast<EConsoleVariableFlags>(0x40));

static int32 LogFogChanged = 0;
static FAutoConsoleVariableRef CVarLogFogChanged(
	TEXT("Fort.LogFogChanged"),
	LogFogChanged,
	TEXT("Should we log out when fog changes, this can happen on tick"),
	ECVF_Default);

static bool IsLightingSkippedForServer(const AActor* Actor)
{
	return IsRunningDedicatedServer() && (Actor->GetNetDriverName() == NAME_None || Actor->GetNetDriverName() == NAME_GameNetDriver);
}

FDirectionalLightValues::FDirectionalLightValues(EFortDayPhase DayPhase)
{
	Brightness = 1.5f;
	VolumetricScatteringIntensity = 1.0f;

	switch (DayPhase)
	{
	case EFortDayPhase::Morning:
		LightColor = FColor(255, 153, 195);
		break;
	case EFortDayPhase::Day:
		LightColor = FColor(255, 235, 186);
		Brightness = 3.0f;
		break;
	case EFortDayPhase::Evening:
		LightColor = FColor(255, 155, 114);
		break;
	case EFortDayPhase::Night:
		LightColor = FColor(19, 136, 255);
		break;
	default:
		UE_LOG(LogFortDayNight, Error, TEXT("Invalid Day Phase in FDirectionalLightValues constructor!"));
		break;
	}
}

FExponentialHeightFogValues::FExponentialHeightFogValues()
	: FogDensity(0.2f)
	, FogHeightFalloff(0.5f)
	, FogMaxOpacity(1.0f)
	, StartDistance(1200.0f)
	, DirectionalInscatteringExponent(4.0f)
	, DirectionalInscatteringStartDistance(10000.0f)
	, DirectionalInscatteringColor(FLinearColor::Black)
	, FogInscatteringColor(FLinearColor::Black)
	, VolumetricFogScatteringDistribution(0.6f)
	, VolumetricFogAlbedo(FColor::White)
	, VolumetricFogExtinctionScale(1.0f)
	, VolumetricFogDistance(6000.0f)
{
	SecondFogData.FogDensity = 0.0f;
}

FExponentialHeightFogValues::FExponentialHeightFogValues(EFortDayPhase DayPhase)
	: FogDensity(0.2f)
	, FogHeightFalloff(0.5f)
	, FogMaxOpacity(1.0f)
	, StartDistance(1200.0f)
	, DirectionalInscatteringExponent(4.0f)
	, DirectionalInscatteringStartDistance(10000.0f)
	, VolumetricFogScatteringDistribution(0.6f)
	, VolumetricFogAlbedo(FLinearColor::White)
	, VolumetricFogExtinctionScale(1.0f)
	, VolumetricFogDistance(6000.0f)
{
	switch (DayPhase)
	{
	case EFortDayPhase::Morning:
		FogInscatteringColor = FColor(81, 72, 166);
		DirectionalInscatteringColor = FColor(255, 217, 185);
		break;
	case EFortDayPhase::Day:
		FogInscatteringColor = FColor(118, 135, 245);
		DirectionalInscatteringColor = FColor(192, 245, 236);
		break;
	case EFortDayPhase::Evening:
		FogInscatteringColor = FColor(36, 46, 61);
		DirectionalInscatteringColor = FColor(213, 89, 93);
		break;
	case EFortDayPhase::Night:
		FogDensity = 1.0f;
		FogHeightFalloff = 1.0f;
		StartDistance = 600.0f;
		FogInscatteringColor = FColor(14, 34, 50);
		DirectionalInscatteringColor = FColor(76, 81, 148);
		break;
	default:
		UE_LOG(LogFortDayNight, Error, TEXT("Invalid Day Phase in FExponentialHeightFogValues constructor!"));
		break;
	}

	SecondFogData.FogDensity = 0.0f;
}

FSkyAtmosphereValues::FSkyAtmosphereValues()
	: RayleighScatteringScale(0.0331f)
	, RayleighScattering(FColor(45, 104, 255))
	, RayleighExponentialDistribution(8.0f)
	, MieScatteringScale(0.003996f)
	, MieScattering(FColor::White)
	, MieAbsorptionScale(0.000444f)
	, MieAbsorption(FColor::White)
	, MieAnisotropy(0.8f)
	, MieExponentialDistribution(1.2f)
	, OtherAbsorptionScale(0.001881f)
	, OtherAbsorption(FColor(88, 255, 12))
	, SkyLuminanceFactor(FLinearColor::White)
	, AerialPespectiveViewDistanceScale(1.0f)
	, HeightFogContribution(1.0f)
{
}

FDayPhaseInfo::FDayPhaseInfo()
	: TimePhaseBegins(0.0f)
	, PhaseLengthInHours(0.0f)
	, PercentageTransitionIn(0.0f)
	, TransitionInTimeInMinutes(0.0f)
	, PercentageTransitionOut(0.0f)
	, TransitionOutTimeInMinutes(0.0f)
	, DirectionalLightValues(EFortDayPhase::Day)
	, ExpHeightFogValues(EFortDayPhase::Day)
	, LowPriPostProcessComponent(nullptr)
	, SkyMaterialInstance(nullptr)
	, StarMapMaterialInstance(nullptr)
{
}

FDayPhaseInfo::FDayPhaseInfo(EFortDayPhase DayPhase)
	: PhaseLengthInHours(0.0f)
	, TransitionInTimeInMinutes(0.0f)
	, TransitionOutTimeInMinutes(0.0f)
	, DirectionalLightValues(DayPhase)
	, ExpHeightFogValues(DayPhase)
	, LowPriPostProcessComponent(nullptr)
	, SkyMaterialInstance(nullptr)
	, StarMapMaterialInstance(nullptr)
{
	switch (DayPhase)
	{
	case EFortDayPhase::Morning:
		TimePhaseBegins = 5.0f;
		PercentageTransitionIn = 0.25f;
		PercentageTransitionOut = 0.75f;
		PhaseStartAnnouncement = TEXT("You have survived the night!");
		break;
	case EFortDayPhase::Day:
		TimePhaseBegins = 6.0f;
		PercentageTransitionIn = 0.0f;
		PercentageTransitionOut = 1.0f;
		PhaseStartAnnouncement = TEXT("The sun has risen.  Explore!  Scavenge!");
		break;
	case EFortDayPhase::Evening:
		TimePhaseBegins = 20.0f;
		PercentageTransitionIn = 0.0f;
		PercentageTransitionOut = 1.0f;
		PhaseStartAnnouncement = TEXT("The sun is setting.  Build defenses!");
		break;
	case EFortDayPhase::Night:
		TimePhaseBegins = 22.0f;
		PercentageTransitionIn = 0.0f;
		PercentageTransitionOut = 0.0357143f;
		PhaseStartAnnouncement = TEXT("Night is here; protect the base!");
		break;
	default:
		UE_LOG(LogFortDayNight, Error, TEXT("Invalid Day Phase in FDayPhaseInfo constructor!"));
		break;
	}
}

AFortTimeOfDayManager::AFortTimeOfDayManager(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
#if WITH_EDITORONLY_DATA
	struct FConstructorStatics
	{
		FName ID_Lighting;
		FText NAME_Lighting;
		FConstructorStatics()
			: ID_Lighting(TEXT("Lighting"))
			, NAME_Lighting(NSLOCTEXT("SpriteCategory", "Lighting", "Lighting"))
		{
		}
	};
	static FConstructorStatics ConstructorStatics;
#endif

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_DuringPhysics;
	bAllowReceiveTickEventOnDedicatedServer = false;

#if WITH_EDITORONLY_DATA
	CurrentTimeOfDayEditing = EFortDayPhase::Day;
	CurrentTimeOfDayEditingInHours = AFortTimeOfDayManager::GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing);
	bUseSpecificTimeOfDayEditing = false;
	SpecificTimeOfDayEditing = 6.0f;
	SpecificTimeOfDayEditingString = FString::Printf(TEXT("%02d:%02d"), (int32)SpecificTimeOfDayEditing, (int32)(SpecificTimeOfDayEditing * 60.0f - (float)(int32)SpecificTimeOfDayEditing * 60.0f));
	bPIEWithTimeFrozen = false;
	bUseOverrideLightAngle = false;
	OverrideLightAngle = FRotator(238.0f, -30.0f, 0.0f);
#endif

	TimeOfDay = 6.0f;
	TimeOfDayReplicated = 6.0f;
	CurrentDayNightPhase = EFortDayPhase::Day;
	TransitionFromPhase = EFortDayPhase::Day;
	TransitionToPhase = EFortDayPhase::Day;
	DefaultTimeOfDaySpeed = 60.0f;
	StartTimeOfDayInGame = 6.0f;
	TimeOfDaySpeed = 60.0f;
	bSkipNight = false;
	bTimeStarted = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("MySceneComponent"));

	DirectionalLightComponent = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("DayNightDirectionalLightComponent"));
	DirectionalLightComponent->SetRelativeRotation_Direct(FRotator(0.0f, 0.0f, 0.0f));
	DirectionalLightComponent->bAffectTranslucentLighting = false;
	DirectionalLightComponent->CascadeDistributionExponent = 1.0f;
	DirectionalLightComponent->SetupAttachment(RootComponent);

	ActiveHeightFogComponent = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("ActiveHeightFogComponent"));
	ActiveHeightFogComponent->SetupAttachment(RootComponent);
	ActiveHeightFogComponent->bEnableVolumetricFog = true;
	ActiveHeightFogComponent->bOverrideLightColorsWithFogInscatteringColors = true;

	SkyLightComp = CreateDefaultSubobject<USkyLightComponent>(TEXT("SkyLightComponent"));
	SkyLightComp->Mobility = EComponentMobility::Movable;
	SkyLightComp->SourceType = SLS_SpecifiedCubemap;
	SkyLightComp->bLowerHemisphereIsBlack = false;
	SkyLightComp->SetupAttachment(RootComponent);

	RainParticleSystemComp = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("RainParticleSystemComponent"));
	RainParticleSystemComp->bAutoActivate = false;
	RainParticleSystemComp->SetupAttachment(RootComponent);

	static const FName NAME_NoCollision(TEXT("NoCollision"));

	SunOrMoonMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SunMeshComponent"));
	SunOrMoonMeshComp->SetCollisionProfileName(NAME_NoCollision);
	SunOrMoonMeshComp->CastShadow = false;
	SunOrMoonMeshComp->bReceivesDecals = false;
	SunOrMoonMeshComp->TranslucencySortPriority = -1001;
	SunOrMoonMeshComp->bAllowCullDistanceVolume = false;
	SunOrMoonMeshComp->SetupAttachment(RootComponent);

	SkyDomeMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SkyDomeMeshComp"));
	SkyDomeMeshComp->SetCollisionProfileName(NAME_NoCollision);
	SkyDomeMeshComp->CastShadow = false;
	SkyDomeMeshComp->bReceivesDecals = false;
	SkyDomeMeshComp->TranslucencySortPriority = -1000;
	SkyDomeMeshComp->bAllowCullDistanceVolume = false;
	SkyDomeMeshComp->bVisibleInRayTracing = false;
	SkyDomeMeshComp->SetMobility(EComponentMobility::Static);
	SkyDomeMeshComp->SetupAttachment(RootComponent);

	StarMapMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StarMapMeshComponent"));
	StarMapMeshComp->SetCollisionProfileName(NAME_NoCollision);
	StarMapMeshComp->CastShadow = false;
	StarMapMeshComp->bReceivesDecals = false;
	StarMapMeshComp->TranslucencySortPriority = -1002;
	StarMapMeshComp->bAllowCullDistanceVolume = false;
	StarMapMeshComp->SetMobility(EComponentMobility::Static);
	StarMapMeshComp->SetupAttachment(RootComponent);

	MorningPostProcessComponent = CreateDefaultSubobject<UPostProcessComponent>(TEXT("MorningPostProcessComponent"));
	DayPhasePostProcessComponent[(int32)EFortDayPhase::Morning] = MorningPostProcessComponent;
	DayPostProcessComponent = CreateDefaultSubobject<UPostProcessComponent>(TEXT("DayPostProcessComponent"));
	DayPhasePostProcessComponent[(int32)EFortDayPhase::Day] = DayPostProcessComponent;
	EveningPostProcessComponent = CreateDefaultSubobject<UPostProcessComponent>(TEXT("EveningPostProcessComponent"));
	DayPhasePostProcessComponent[(int32)EFortDayPhase::Evening] = EveningPostProcessComponent;
	NightPostProcessComponent = CreateDefaultSubobject<UPostProcessComponent>(TEXT("NightPostProcessComponent"));
	DayPhasePostProcessComponent[(int32)EFortDayPhase::Night] = NightPostProcessComponent;

	for (uint8 PhaseIndex = 0; PhaseIndex < (uint8)EFortDayPhase::NumPhases; ++PhaseIndex)
	{
		const EFortDayPhase DayPhase = (EFortDayPhase)PhaseIndex;

		LightAndFogPhaseSettings[PhaseIndex] = FDayPhaseInfo(DayPhase);

		UPostProcessComponent* PostProcessComponent = DayPhasePostProcessComponent[PhaseIndex];
		PostProcessComponent->bEditableWhenInherited = true;
		PostProcessComponent->Priority = (float)PhaseIndex - 4.0f;
		PostProcessComponent->bUnbound = true;
		PostProcessComponent->SetupAttachment(RootComponent);

		if (DayPhase == EFortDayPhase::Morning)
		{
			LightAndFogPhaseSettings[PhaseIndex].LowPriPostProcessComponent = nullptr;
		}
		else
		{
			LightAndFogPhaseSettings[PhaseIndex].LowPriPostProcessComponent = CreateDefaultSubobject<UPostProcessComponent>(FName(*(FString(TEXT("LowPriClonedPPC")) + IFortTimeOfDayManagerInterface::GetNameOfPhase(DayPhase))), true);
			LightAndFogPhaseSettings[PhaseIndex].LowPriPostProcessComponent->Priority = DayPhasePostProcessComponent[PhaseIndex]->Priority - 4.0f;
			LightAndFogPhaseSettings[PhaseIndex].LowPriPostProcessComponent->bUnbound = true;
			LightAndFogPhaseSettings[PhaseIndex].LowPriPostProcessComponent->SetupAttachment(RootComponent);
		}
	}

	OverridePostProcessComponent = nullptr;
	RainParticleSystemRelativeOffset = FVector(0.0f, 0.0f, 786.0f);
	DistanceToSunOrMoon = 7920000.0f;
	SunScale = 1760.0f;
	MoonScale = 6160.0f;
	bUseStormValues = true;
	StormStrength = 0.0f;
	FogDirectionalInscatteringMultiplier = 1.0f;
	DirectionalLightColorMultiplier = 1.0f;
	TargetDirectionalLightQuat = FQuat(0.0f, 0.0f, 0.0f, 0.0f);
	DirectionalLightRotationUpdateTimeRemaining = 0.0f;
	SafeZoneGamePhaseTimeRemaining = 0.0f;
	bBaseHeightFogOnAltitude = true;
	bStormEffectsActive = false;
	bDebugForceStormEffects = false;
	bHasClonedPPVs = 0;
	bHeightFogEnabled = false;
	SetRemoteRoleForBackwardsCompat(ROLE_SimulatedProxy);
	bReplicates = true;
	bAlwaysRelevant = true;
	NetPriority = 3.0f;
	bBlendingInLightAndFogOverrides = false;
	bBlendingOutLightAndFogOverrides = false;
	BlendingOutLightAndFogOverridesDayPhase = EFortDayPhase::NumPhases;
	LightAndFogOverridesFadeTime = 0.0f;
	CurrentLightAndFogBlendValue = 0.0f;
	bPostProcessMaterialEnabled = true;
	bIsPlayingReplay = false;
	bReceivedReplayTimeOfDay = false;
	NetDormancy = DORM_Awake;
}

void AFortTimeOfDayManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AFortTimeOfDayManager, TimeOfDay, COND_InitialOnly);
	DOREPLIFETIME(AFortTimeOfDayManager, bHeightFogEnabled);
	DOREPLIFETIME(AFortTimeOfDayManager, bTimeStarted);
	DOREPLIFETIME(AFortTimeOfDayManager, TimeOfDayReplicated);
	DOREPLIFETIME(AFortTimeOfDayManager, TimeOfDaySpeed);
	DOREPLIFETIME(AFortTimeOfDayManager, WeatherComponent);
	DISABLE_REPLICATED_PRIVATE_PROPERTY(AActor, bHidden);
	DOREPLIFETIME(AFortTimeOfDayManager, bServerTODIsVisible);
	DOREPLIFETIME_CONDITION_NOTIFY(AFortTimeOfDayManager, DirectOverrides, COND_None, REPNOTIFY_Always);
}

void AFortTimeOfDayManager::PostInitProperties()
{
	Super::PostInitProperties();

	UpdatePhaseLengths();

	if (GEngine && !HasAnyFlags(RF_ClassDefaultObject))
	{
		if (UDataDrivenCVarEngineSubsystem* DataDrivenCVarSubsystem = GEngine->GetEngineSubsystem<UDataDrivenCVarEngineSubsystem>())
		{
			decltype(DataDrivenCVarSubsystem->OnDataDrivenCVarDelegate)::FDelegate DataDrivenCVarDelegate;
			DataDrivenCVarDelegate.BindUFunction(this, GET_FUNCTION_NAME_CHECKED(AFortTimeOfDayManager, OnDataDrivenCVarChangedEditorOnly));
			DataDrivenCVarSubsystem->OnDataDrivenCVarDelegate.AddUnique(DataDrivenCVarDelegate);
		}
	}
}

void AFortTimeOfDayManager::BeginDestroy()
{
	if (GEngine && !HasAnyFlags(RF_ClassDefaultObject))
	{
		if (UDataDrivenCVarEngineSubsystem* DataDrivenCVarSubsystem = GEngine->GetEngineSubsystem<UDataDrivenCVarEngineSubsystem>())
		{
			DataDrivenCVarSubsystem->OnDataDrivenCVarDelegate.RemoveAll(this);
		}
	}

	Super::BeginDestroy();
}

void AFortTimeOfDayManager::PostLoad()
{
	Super::PostLoad();

	UpdatePhaseLengths();

	if (DirectionalLightComponent && DirectionalLightComponent->Mobility != EComponentMobility::Movable)
	{
		DirectionalLightComponent->LightFunctionMaterial = nullptr;
	}

	if (GIsEditor && !HasAnyFlags(RF_ClassDefaultObject))
	{
		UWorld* World = GetWorld();
		if (World && !World->IsGameWorld())
		{
			if (HasAnyFlags(RF_Transient))
			{
				FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &AFortTimeOfDayManager::OnObjectPropertyChanged);
			}
			else
			{
				World->DestroyActor(this, false, true);
			}
		}
	}
}

void AFortTimeOfDayManager::OnObjectPropertyChanged(UObject* Object, FPropertyChangedEvent& PropertyChangedEvent)
{
	if (Object)
	{
		for (uint8 PhaseIndex = 1; PhaseIndex < (uint8)EFortDayPhase::NumPhases; ++PhaseIndex)
		{
			if (DayPhasePostProcessComponent[PhaseIndex] == Object)
			{
				UpdateLowPriPostProcessComponent((EFortDayPhase)PhaseIndex);
				return;
			}
		}
	}
	else
	{
		ensure(Object);
	}
}

void AFortTimeOfDayManager::PreInitializeComponents()
{
	UGameFrameworkComponentManager::AddGameFrameworkComponentReceiver(this);

	Super::PreInitializeComponents();

	TimeOfDay = StartTimeOfDayInGame;
	TimeOfDayReplicated = StartTimeOfDayInGame;
}

void AFortTimeOfDayManager::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	UE_LOG(LogFortDayNight, Log, TEXT("AFortTimeOfDayManager::PostInitializeComponents: World is \"%s\", this is \"%s\""), *GetNameSafe(GetWorld()), *GetNameSafe(this));

	SetupPostProcessMaterial(nullptr);
	SetTimeOfDaySpeed(DefaultTimeOfDaySpeed);

#if WITH_EDITORONLY_DATA
	if (GetWorld()->IsPlayInEditor())
	{
		float EditorTimeOfDay;
		if (bUseSpecificTimeOfDayEditing)
		{
			EditorTimeOfDay = SpecificTimeOfDayEditing;
		}
		else if (CurrentTimeOfDayEditing != EFortDayPhase::NumPhases)
		{
			EditorTimeOfDay = GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing);
		}
		else
		{
			EditorTimeOfDay = StartTimeOfDayInGame;
		}

		SetTimeOfDay(EditorTimeOfDay);

		if (bPIEWithTimeFrozen)
		{
			SetTimeOfDaySpeed(0.0f);
		}

		bTimeStarted = true;
	}
#endif

	SetTimeOfDay(TimeOfDay);

	if (ActiveHeightFogComponent)
	{
		SetHeightFogEnabled(ActiveHeightFogComponent->GetVisibleFlag());
	}
	else
	{
		UE_LOG(LogFortDayNight, Warning, TEXT("No ActiveHeightFogComponent found during AFortTimeOfDayManager::PostInitializeComponents()!"));
	}
}

void AFortTimeOfDayManager::BeginPlay()
{
	AActor* OwnerActor = GetOwner();
	const bool bOwnedByGameplayVolumeOrPlayspace = OwnerActor && (OwnerActor->IsA(AGameplayVolume::StaticClass()) || OwnerActor->IsA(APlayspace::StaticClass()));

	if (GetLocalRole() == ROLE_Authority && !bOwnedByGameplayVolumeOrPlayspace)
	{
		NotifyGameStateOfDayPhaseHandler(false);
	}

	Super::BeginPlay();

	UWorld* World = GetWorld();
	bIsPlayingReplay = World && World->IsPlayingReplay();
	bReceivedReplayTimeOfDay = false;

	if (GetLocalRole() != ROLE_Authority)
	{
		OnRep_TimeOfDay();

		if (bOwnedByGameplayVolumeOrPlayspace || bStartInvisible)
		{
			SetTimeOfDayManagerVisibility(false);
		}
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		if (MaterialParameterCollection)
		{
			if (ensure(World))
			{
				MaterialParameterCollectionInstance = World->GetParameterCollectionInstance(MaterialParameterCollection);
			}
		}

		FTimerHandle StormStateTimerHandle;
		GetWorldTimerManager().SetTimer(StormStateTimerHandle, this, &AFortTimeOfDayManager::PollStormState, 3.0f, true, -1.0f);
	}
}

void AFortTimeOfDayManager::PollStormState()
{
	AFortThreatVisualsManager* ThreatVisualsManager = AFortThreatVisualsManager::GetThreatVisualsManager(this);
	const bool bWasStormEffectsActive = bStormEffectsActive;

	if ((ThreatVisualsManager && ThreatVisualsManager->StormsExist()) || bDebugForceStormEffects)
	{
		bStormEffectsActive = true;
		if (!bWasStormEffectsActive)
		{
			OnStormStart();
		}
	}
	else
	{
		bStormEffectsActive = false;
		if (bWasStormEffectsActive)
		{
			OnStormEnd();
		}
	}
}

void AFortTimeOfDayManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameFrameworkComponentManager::RemoveGameFrameworkComponentReceiver(this);

	if (GetLocalRole() == ROLE_Authority)
	{
		NotifyGameStateOfDayPhaseHandler(true);

		if (UWorld* World = GetWorld())
		{
			World->GameStateSetEvent.RemoveAll(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AFortTimeOfDayManager::Destroyed()
{
	Super::Destroyed();

	for (int32 PhaseIndex = 0; PhaseIndex < (int32)EFortDayPhase::NumPhases; ++PhaseIndex)
	{
		if (LightAndFogPhaseSettingOverrides[PhaseIndex])
		{
			LightAndFogPhaseSettingOverrides[PhaseIndex]->MarkAsGarbage();
			LightAndFogPhaseSettingOverrides[PhaseIndex] = nullptr;
		}
	}
}

void AFortTimeOfDayManager::OnConstruction(const FTransform& Transform)
{
	if (!HasAnyFlags(RF_ClassDefaultObject) && LastEnabledInhibitor == nullptr)
	{
		SetupComponents();
	}
}

void AFortTimeOfDayManager::PostDuplicate(bool bDuplicateForPIE)
{
	if (bDuplicateForPIE && !HasAnyFlags(RF_ClassDefaultObject))
	{
		SetupComponents();
	}
}

void AFortTimeOfDayManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	PositionRainParticleSystem();

	if (!HasInhibitors())
	{
		UpdateTimeOfDay(DeltaSeconds);
		UpdateLighting(DeltaSeconds);
	}

	UpdateSafeZoneMaterialParameters();
	ProcessQueuedDayPhaseChangeDelegates(false);
}

void AFortTimeOfDayManager::PositionRainParticleSystem()
{
	if (GetNetMode() != NM_DedicatedServer && IsVisible())
	{
		if (RainParticleSystemComp && RainParticleSystemComp->IsActive())
		{
			if (ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
			{
				RainParticleSystemComp->SetWorldLocation(PlayerCharacter->GetActorLocation() + RainParticleSystemRelativeOffset);
			}
		}
	}
}

void AFortTimeOfDayManager::SetActorHiddenInGame(bool bNewHidden)
{
	Super::SetActorHiddenInGame(bNewHidden);

	if (bTODOverrideSetHiddenInGame)
	{
		TArray<USceneComponent*> SceneComponents;
		GetComponents(SceneComponents);

		for (USceneComponent* SceneComponent : SceneComponents)
		{
			if (SceneComponent)
			{
				if (SceneComponent->IsA(UExponentialHeightFogComponent::StaticClass()))
				{
					SetHeightFogEnabled(!bNewHidden);
				}
				else
				{
					SceneComponent->SetVisibility(!bNewHidden);
				}
			}
		}
	}
}

#if WITH_EDITOR
bool AFortTimeOfDayManager::IsSelectable() const
{
	if (!HasAnyFlags(RF_Transient))
	{
		return true;
	}

	AWorldSettings* WorldSettings = GetWorldSettings();
	return WorldSettings && WorldSettings->IsA(AFortWorldSettings::StaticClass()) && CastChecked<AFortWorldSettings>(WorldSettings)->bEditableTimeOfDayManager;
}

void AFortTimeOfDayManager::PostEditMove(bool bFinished)
{
	Super::PostEditMove(bFinished);

	OverrideLightAngle = GetActorRotation();
}
#endif

void AFortTimeOfDayManager::NotifyGameStateOfDayPhaseHandler(bool bClearHandler)
{
	if (GetLocalRole() == ROLE_Authority)
	{
		if (UWorld* World = GetWorld())
		{
			if (AFortGameStateBase* FortGameState = World->GetGameState<AFortGameStateBase>())
			{
				if (bClearHandler)
				{
					if (FortGameState->GetTimeOfDayManager().GetInterface() == static_cast<IFortTimeOfDayManagerInterface*>(this))
					{
						UE_LOG(LogFortDayNight, Log, TEXT("Day phase actor %s is clearing itself as the day phase handler for the GameState on World %s."), *GetName(), *GetNameSafe(GetWorld()));
						FortGameState->SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface>());
					}
				}
				else
				{
					UE_LOG(LogFortDayNight, Log, TEXT("Day phase actor %s is setting itself as the day phase handler for the GameState on World %s."), *GetName(), *GetNameSafe(GetWorld()));
					FortGameState->SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface>(this));
				}
			}
			else if (World->GetGameState() == nullptr)
			{
				UE_LOG(LogFortDayNight, Warning, TEXT("Day phase actor %s found NULL game state when attempting to get GameState from World %s."), *GetName(), *GetNameSafe(GetWorld()));
				World->GameStateSetEvent.AddUObject(this, &AFortTimeOfDayManager::OnGameStateSet);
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

void AFortTimeOfDayManager::OnGameStateSet(AGameStateBase* GameState)
{
	NotifyGameStateOfDayPhaseHandler(false);

	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.RemoveAll(this);
	}
}

#if WITH_EDITOR
float AFortTimeOfDayManager::GetTimeAsFloat(const FString& TimeString)
{
	const TCHAR* Str = *TimeString;
	TCHAR Digits[3];
	uint32 NumDigits = 0;

	if (FChar::IsDigit(*Str))
	{
		bool bHasTwoDigits;
		while (true)
		{
			bHasTwoDigits = NumDigits == 2;
			if (NumDigits >= 2)
			{
				break;
			}

			Digits[NumDigits++] = *Str++;

			if (!FChar::IsDigit(*Str))
			{
				bHasTwoDigits = NumDigits == 2;
				break;
			}
		}

		if (bHasTwoDigits && FChar::IsDigit(*Str) && !FChar::IsDigit(Str[1]))
		{
			--Str;
			NumDigits = 1;
		}
	}

	Digits[NumDigits] = 0;
	if (NumDigits == 0)
	{
		return -1.0f;
	}

	float Hours = FCString::Atof(Digits);

	bool bIsPM = false;
	bool bIsAM = false;
	if (*Str == TEXT('P') || *Str == TEXT('p'))
	{
		bIsPM = true;
	}
	else if (*Str == TEXT('A') || *Str == TEXT('a'))
	{
		bIsAM = true;
	}

	if (!FChar::IsDigit(*Str))
	{
		do
		{
			if (*Str == 0)
			{
				break;
			}
			++Str;
		}
		while (!FChar::IsDigit(*Str));
	}

	uint32 NumMinuteDigits = 0;
	while (FChar::IsDigit(*Str) && NumMinuteDigits < 2)
	{
		Digits[NumMinuteDigits++] = *Str++;
	}

	Digits[NumMinuteDigits] = 0;

	float Minutes = 0.0f;
	if (NumMinuteDigits != 0)
	{
		Minutes = FCString::Atof(Digits);
		if (Minutes > 60.0f)
		{
			Minutes = 0.0f;
		}
	}

	float Result = Hours + Minutes * (1.0f / 60.0f);

	if (Result > 0.0f && Result < 12.0f)
	{
		if (bIsPM || *Str == TEXT('P') || *Str == TEXT('p'))
		{
			Result += 12.0f;
		}
	}
	else if (Result >= 12.0f && Result < 13.0f)
	{
		if (!bIsAM && *Str != TEXT('A') && *Str != TEXT('a'))
		{
			return Result;
		}
		Result -= 12.0f;
	}

	if (Result == 24.0f)
	{
		return 0.0f;
	}

	if (Result > 24.0f || Result < 0.0f)
	{
		return -1.0f;
	}

	return Result;
}

void AFortTimeOfDayManager::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property)
	{
		const FName PropertyName = PropertyChangedEvent.Property->GetFName();

		if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortTimeOfDayManager, SpecificTimeOfDayEditingString))
		{
			const float ParsedTimeOfDay = GetTimeAsFloat(SpecificTimeOfDayEditingString);
			if (ParsedTimeOfDay >= 0.0f)
			{
				SpecificTimeOfDayEditing = ParsedTimeOfDay;
			}

			SpecificTimeOfDayEditingString = FString::Printf(TEXT("%02d:%02d"), (int32)SpecificTimeOfDayEditing, (int32)(SpecificTimeOfDayEditing * 60.0f - (float)(int32)SpecificTimeOfDayEditing * 60.0f));
		}
		else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortTimeOfDayManager, SpecificTimeOfDayEditing))
		{
			SpecificTimeOfDayEditing = FMath::Clamp(SpecificTimeOfDayEditing, 0.0f, 24.0f);
			if (SpecificTimeOfDayEditing == 24.0f)
			{
				SpecificTimeOfDayEditing = 0.0f;
			}

			SpecificTimeOfDayEditingString = FString::Printf(TEXT("%02d:%02d"), (int32)SpecificTimeOfDayEditing, (int32)(SpecificTimeOfDayEditing * 60.0f - (float)(int32)SpecificTimeOfDayEditing * 60.0f));
		}
		else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortTimeOfDayManager, CurrentTimeOfDayEditing))
		{
			CurrentTimeOfDayEditingInHours = GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing);
		}
		else if (PropertyName == GET_MEMBER_NAME_CHECKED(FSkyLightValues, Cubemap))
		{
			if (LightAndFogPhaseSettings[0].SkyLightValues.Cubemap == nullptr)
			{
				for (int32 PhaseIndex = (int32)EFortDayPhase::NumPhases - 1; PhaseIndex > 0; --PhaseIndex)
				{
					if (LightAndFogPhaseSettings[PhaseIndex].SkyLightValues.Cubemap)
					{
						LightAndFogPhaseSettings[0].SkyLightValues.Cubemap = LightAndFogPhaseSettings[PhaseIndex].SkyLightValues.Cubemap;
						break;
					}
				}
			}

			if (LightAndFogPhaseSettings[0].SkyLightValues.Cubemap)
			{
				for (int32 PhaseIndex = 1; PhaseIndex < (int32)EFortDayPhase::NumPhases; ++PhaseIndex)
				{
					if (LightAndFogPhaseSettings[PhaseIndex].SkyLightValues.Cubemap == nullptr)
					{
						LightAndFogPhaseSettings[PhaseIndex].SkyLightValues.Cubemap = LightAndFogPhaseSettings[PhaseIndex - 1].SkyLightValues.Cubemap;
					}
				}
			}
		}
		else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortTimeOfDayManager, bUsePerDayPhaseSkylightCubemaps))
		{
			if (!bUsePerDayPhaseSkylightCubemaps)
			{
				for (int32 PhaseIndex = 0; PhaseIndex < (int32)EFortDayPhase::NumPhases; ++PhaseIndex)
				{
					LightAndFogPhaseSettings[PhaseIndex].SkyLightValues.Cubemap = nullptr;
				}
			}

			for (int32 PhaseIndex = 0; PhaseIndex < (int32)EFortDayPhase::NumPhases; ++PhaseIndex)
			{
				LightAndFogPhaseSettings[PhaseIndex].SkyLightValues.bAllowCubeMapSetting = bUsePerDayPhaseSkylightCubemaps;
			}
		}
		else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortTimeOfDayManager, BasePostProcessMaterial))
		{
			SetupPostProcessMaterial(nullptr);
		}
	}

	UpdatePhaseLengths();
	UpdateLighting(0.0f);

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

#if WITH_EDITOR
bool FTimeOfDayEditorViewSettings::PostEditChangeProperty(const FPropertyChangedEvent& PropertyChangedEvent, FName StructPropertyName, TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager)
{
	if (!PropertyChangedEvent.Property || !PropertyChangedEvent.MemberProperty || PropertyChangedEvent.MemberProperty->GetFName() != StructPropertyName)
	{
		return false;
	}

	const FName PropertyName = PropertyChangedEvent.Property->GetFName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(FTimeOfDayEditorViewSettings, SpecificTimeOfDayEditingString))
	{
		const float ParsedTimeOfDay = AFortTimeOfDayManager::GetTimeAsFloat(SpecificTimeOfDayEditingString);
		if (ParsedTimeOfDay >= 0.0f)
		{
			SpecificTimeOfDayEditing = ParsedTimeOfDay;
		}

		SpecificTimeOfDayEditingString = FString::Printf(TEXT("%02d:%02d"), (int32)SpecificTimeOfDayEditing, (int32)(SpecificTimeOfDayEditing * 60.0f - (float)(int32)SpecificTimeOfDayEditing * 60.0f));
		return true;
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(FTimeOfDayEditorViewSettings, SpecificTimeOfDayEditing))
	{
		SpecificTimeOfDayEditingString = FString::Printf(TEXT("%02d:%02d"), (int32)SpecificTimeOfDayEditing, (int32)(SpecificTimeOfDayEditing * 60.0f - (float)(int32)SpecificTimeOfDayEditing * 60.0f));
		return true;
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(FTimeOfDayEditorViewSettings, CurrentTimeOfDayEditing) && TimeOfDayManager.GetObject() && TimeOfDayManager.GetInterface())
	{
		CurrentTimeOfDayEditingInHours = TimeOfDayManager->GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing);
	}

	return true;
}
#endif

static const FName NAME_ThirtySecondsUntilDawn("ThirtySecondsUntilDawn");
static const FName NAME_TwoMinutesUntilNight("TwoMinutesUntilNight");
static const FName NAME_ThirtySecondsUntilNight("ThirtySecondsUntilNight");

void AFortTimeOfDayManager::MatchStarted()
{
	bTimeStarted = true;
	FlushNetDormancy();
}

void AFortTimeOfDayManager::ForceTimeStarted()
{
	bTimeStarted = true;
	FlushNetDormancy();
}

void AFortTimeOfDayManager::ForceResetTimeOfDaySpeed()
{
	FastForwardTargetTimeOfDay = -1.0f;
	SetTimeOfDaySpeedFactor(1.0f, true);
}

float AFortTimeOfDayManager::GetTimeOfDay() const
{
	return TimeOfDay;
}

bool AFortTimeOfDayManager::SetTimeOfDay(const float InTimeOfDay)
{
	if (InTimeOfDay < 0.0f || InTimeOfDay >= 24.0f)
	{
		return false;
	}

	TimeOfDay = InTimeOfDay;
	TimeOfDayReplicated = InTimeOfDay;
	FlushNetDormancy();
	UpdateTimeOfDay(0.0f);

	UE_LOG(LogFortDayNight, Verbose, TEXT("SetTimeOfDay(%p) NewTimeOfDay(%f)"), this, TimeOfDay);
	return true;
}

float AFortTimeOfDayManager::GetTimePerCycle() const
{
	return 24.0f / GetTimeOfDaySpeed();
}

float AFortTimeOfDayManager::GetDefaultTimeOfDaySpeed() const
{
	return DefaultTimeOfDaySpeed;
}

float AFortTimeOfDayManager::GetTimeOfDaySpeed() const
{
	return TimeOfDaySpeed;
}

bool AFortTimeOfDayManager::SetTimeOfDaySpeed(const float InTimeOfDaySpeed)
{
	if (InTimeOfDaySpeed < 0.0f)
	{
		return false;
	}

	TimeOfDayReplicated = TimeOfDay;
	TimeOfDaySpeed = InTimeOfDaySpeed;
	ForceNetUpdate();

	UE_LOG(LogFortDayNight, Verbose, TEXT("SetTimeOfDaySpeedInternal(%p) NewTimeOfDay(%f) TimeOfDaySpeed(%f)"), this, TimeOfDay, TimeOfDaySpeed);
	return true;
}

bool AFortTimeOfDayManager::SetTimeOfDaySpeedFactor(const float NewTimeOfDaySpeedFactor, const bool bForceSet)
{
	if (!bForceSet && TimeOfDaySpeed != DefaultTimeOfDaySpeed && TimeOfDaySpeed > 0.0f)
	{
		return false;
	}

	return SetTimeOfDaySpeed(NewTimeOfDaySpeedFactor * DefaultTimeOfDaySpeed);
}

void AFortTimeOfDayManager::SetTimeOfDayManagerVisibility(const bool bVisible)
{
	const FLinearColor FogColor = GetDirectOverrideFogColor();
	UE_LOG(LogFortDayNight, Verbose, TEXT("SetTimeOfDayManagerVisibility(%p) Visible(%d) TimeOfDay(%f) Density(%f) StartDist(%f) Color(%f, %f, %f)"), this, bVisible, TimeOfDay, GetDirectOverrideFogDensity(), GetDirectOverrideFogStartDistance(), FogColor.R, FogColor.G, FogColor.B);

	SetActorHiddenInGame(!bVisible);
	SetPostProcessVolumesEnabled(bVisible);

	if (bVisible)
	{
		if (EnabledVolumeInhibitors.Num() > 0)
		{
			EnableLastInhibitor(EnabledVolumeInhibitors);
		}
		else if (EnabledGlobalInhibitors.Num() <= 0)
		{
			UpdateLighting(0.0f);
		}
		else if (EnabledGlobalInhibitors.Num() > 0)
		{
			EnableLastInhibitor(EnabledGlobalInhibitors);
		}
	}
}

bool AFortTimeOfDayManager::IsVisible() const
{
	return !IsHidden();
}

EFortDayPhase AFortTimeOfDayManager::GetCurrentDayPhase() const
{
	return CurrentDayNightPhase;
}

UDirectionalLightComponent* AFortTimeOfDayManager::GetDirectionalLightComponent() const
{
	return DirectionalLightComponent;
}

UExponentialHeightFogComponent* AFortTimeOfDayManager::GetHeightFogComponent() const
{
	return ActiveHeightFogComponent;
}

void AFortTimeOfDayManager::FastForwardToTime(float FastForwardTimeOfDay, float FastForwardSpeed, float RestoreSpeed)
{
	FastForwardTargetTimeOfDay = FastForwardTimeOfDay;

	if (ensure(!FMath::IsNearlyZero(DefaultTimeOfDaySpeed)))
	{
		if (RestoreSpeed >= 0.0f)
		{
			FastForwardRestoreSpeedFactor = RestoreSpeed / DefaultTimeOfDaySpeed;
		}
		else
		{
			FastForwardRestoreSpeedFactor = TimeOfDaySpeed / DefaultTimeOfDaySpeed;
		}
	}

	bFastForwardCanReachTarget = TimeOfDay < FastForwardTargetTimeOfDay;
	SetTimeOfDaySpeedFactor(FastForwardSpeed, true);
}

void AFortTimeOfDayManager::FastForwardToTime_ByDuration(float FastForwardTimeOfDay, float FastForwardDuration, float RestoreSpeed)
{
	if (FastForwardDuration > 0.0f)
	{
		float HoursToFastForward = FastForwardTimeOfDay - TimeOfDay;
		if (HoursToFastForward != 0.0f)
		{
			if (HoursToFastForward < 0.0f)
			{
				HoursToFastForward += 24.0f;
			}

			FastForwardToTime(FastForwardTimeOfDay, (HoursToFastForward * 3600.0f) / (FastForwardDuration * DefaultTimeOfDaySpeed), RestoreSpeed);
		}
	}
	else
	{
		UE_LOG(LogFortDayNight, Error, TEXT("AFortTimeOfDayManager::FastForwardToTime_OverTime() called with duration of 0.0 or less"));
	}
}

void AFortTimeOfDayManager::SetInhibitorFogOverrides(const FTimeOfDayDirectOverrides& InhibitorOverrides)
{
	OverrideFogColor = InhibitorOverrides.OverriddenFogColor;
	OverrideFogStartDistance = InhibitorOverrides.OverriddenFogStartDistance;
	OverrideFogDensity = InhibitorOverrides.OverriddenFogDensity;
	UpdateLighting(0.0f);
}

void AFortTimeOfDayManager::SetWeatherComponent(UFortTimeOfDayWeatherComponent* InWeatherComponent)
{
	ensure(!WeatherComponent || !InWeatherComponent || WeatherComponent == InWeatherComponent);
	WeatherComponent = InWeatherComponent;
	OnWeatherComponentSet.Broadcast(WeatherComponent);
	FlushNetDormancy();
}

void AFortTimeOfDayManager::OnRep_TimeOfDay()
{
	if (bIsPlayingReplay)
	{
		bReceivedReplayTimeOfDay = true;
	}

	if (bIsLocalTimeOfDayManager)
	{
		TimeOfDayReplicated = TimeOfDay;
		return;
	}

	TimeOfDay = TimeOfDayReplicated;

	const EFortDayPhase NewDayPhase = CalculateDayPhase();
	if (NewDayPhase != CurrentDayNightPhase)
	{
		CurrentDayNightPhase = NewDayPhase;

		if (EnabledVolumeInhibitors.Num() <= 0 && EnabledGlobalInhibitors.Num() <= 0)
		{
			UpdateSkyMaterials();

			if (!IsTemplate())
			{
				OnDayPhaseChange();
			}

			OnDayPhaseChangeEvent.Broadcast(CurrentDayNightPhase, GetPreviousDayPhase(), false);

			if (bPerformOnDayPhaseChangeEventTimeSlicing)
			{
				if (DayPhaseChangeDelegates.Num() > 0)
				{
					if (DelegatesQueuedForProcessingDayPhaseChange.Num() > 0)
					{
						UE_LOG(LogFortDayNight, Warning, TEXT("AFortTimeOfDayManager::OnRep_TimeOfDay: %d delegates queued from last day phase change have not been handled.  Forcing them all to be handled now."), DelegatesQueuedForProcessingDayPhaseChange.Num());
						ProcessQueuedDayPhaseChangeDelegates(true);
					}

					for (const TPair<FObjectKey, FDayNightPhaseChangeSignature>& DayPhaseChangeDelegate : DayPhaseChangeDelegates)
					{
						DelegatesQueuedForProcessingDayPhaseChange.Add(DayPhaseChangeDelegate.Value);
					}
				}
			}
		}
	}
}

void AFortTimeOfDayManager::OnRep_TimeOfDayInit(const float OldTimeOfDay)
{
	if (bIsLocalTimeOfDayManager)
	{
		TimeOfDay = OldTimeOfDay;
	}

	if (!bIsPlayingReplay || !bReceivedReplayTimeOfDay)
	{
		TimeOfDayReplicated = TimeOfDay;
	}
}

void AFortTimeOfDayManager::OnRep_TimeOfDaySpeed(const float OldTimeOfDaySpeed)
{
	if (bIsLocalTimeOfDayManager)
	{
		TimeOfDaySpeed = OldTimeOfDaySpeed;
	}
}

void AFortTimeOfDayManager::OnRep_HeightFogEnabled()
{
	SetHeightFogEnabled(bHeightFogEnabled);
}

void AFortTimeOfDayManager::OnRep_ServerTODIsVisible()
{
	const FString VisibleString = bServerTODIsVisible ? TEXT("true") : TEXT("false");
	UE_LOG(LogFortDayNight, Log, TEXT("Setting client actor to visibility state (%s) from server rep notify"), *VisibleString);
	SetTimeOfDayManagerVisibility(bServerTODIsVisible);
}

void AFortTimeOfDayManager::OnRep_DirectOverrides()
{
	OverrideFogDensity = DirectOverrides.OverriddenFogDensity;
	OverrideFogStartDistance = DirectOverrides.OverriddenFogStartDistance;
	OverrideFogColor = DirectOverrides.OverriddenFogColor;

	UE_LOG(LogFortDayNight, Verbose, TEXT("OnRep_DirectOverrides(%p) Density(%f) StartDist(%f) Color(%f, %f, %f)"), this, OverrideFogDensity, OverrideFogStartDistance, OverrideFogColor.R, OverrideFogColor.G, OverrideFogColor.B);

	SpawnOverridePostProcessActor();

	if (EnabledVolumeInhibitors.Num() <= 0 && EnabledGlobalInhibitors.Num() <= 0)
	{
		UpdateLighting(0.0f);
	}
}

bool AFortTimeOfDayManager::UpdateTimeOfDay(float DeltaSeconds)
{
	const EFortDayPhase PreviousDayPhase = CurrentDayNightPhase;
	bool bDayPhaseChanged = false;
	const int32 PreviousHour = (int32)TimeOfDay;

	TimeOfDay += DeltaSeconds * TimeOfDaySpeed * (1.0f / 3600.0f);
	TimeOfDay = FMath::Fmod(TimeOfDay, 24.0f);
	if (TimeOfDay < 0.0f)
	{
		UE_LOG(LogFortDayNight, Warning, TEXT("Time of day is invalid!"));
		TimeOfDay += 24.0f;
	}

	if (FastForwardTargetTimeOfDay > 0.0f)
	{
		if ((float)PreviousHour > TimeOfDay)
		{
			bFastForwardCanReachTarget = true;
		}

		if (TimeOfDay > FastForwardTargetTimeOfDay && bFastForwardCanReachTarget)
		{
			SetTimeOfDaySpeedFactor(FastForwardRestoreSpeedFactor, true);
			FastForwardTargetTimeOfDay = -1.0f;
		}
	}

	if (GetLocalRole() == ROLE_Authority || bIsLocalTimeOfDayManager)
	{
		CurrentDayNightPhase = CalculateDayPhase();

		if (bSkipNight && CurrentDayNightPhase == EFortDayPhase::Night)
		{
			TimeOfDay = GetTimePhaseBegins(EFortDayPhase::Morning);
			CurrentDayNightPhase = CalculateDayPhase();
		}

		bDayPhaseChanged = PreviousDayPhase != CurrentDayNightPhase;

		if (PreviousHour != (int32)TimeOfDay || bDayPhaseChanged)
		{
			TimeOfDayReplicated = TimeOfDay;
			FlushNetDormancy();

			if (bDayPhaseChanged)
			{
				HandleDayPhaseChange();
			}
		}

		if (GetLocalRole() == ROLE_Authority)
		{
			if (AFortGameStateZone* GameStateZone = GetWorld()->GetGameState<AFortGameStateZone>())
			{
				float CurrentTimeOfDaySpeed = TimeOfDaySpeed;
				if (CurrentTimeOfDaySpeed <= 0.0f)
				{
					CurrentTimeOfDaySpeed = DefaultTimeOfDaySpeed;
				}

				const float InverseTimeOfDaySpeed = 1.0f / CurrentTimeOfDaySpeed;
				const int32 SecondsUntilMorning = (int32)((GetFloatHoursUntilDayPhase(EFortDayPhase::Morning) * 3600.0f) * InverseTimeOfDaySpeed);
				const int32 SecondsUntilNight = (int32)((GetFloatHoursUntilDayPhase(EFortDayPhase::Night) * 3600.0f) * InverseTimeOfDaySpeed);

				FFortFeedbackHandle FeedbackHandle;
				if (SecondsUntilMorning == 30)
				{
					FeedbackHandle.EventName = NAME_ThirtySecondsUntilDawn;
				}

				if (SecondsUntilNight == 120)
				{
					FeedbackHandle.EventName = NAME_TwoMinutesUntilNight;
				}
				else if (SecondsUntilNight == 30)
				{
					FeedbackHandle.EventName = NAME_ThirtySecondsUntilNight;
				}

				if (FeedbackHandle.EventName != NAME_None)
				{
					if (AFortFeedbackManager* FeedbackManager = AFortFeedbackManager::GetFeedbackManager(this))
					{
						FeedbackManager->TriggerFeedbackEvent(FeedbackHandle, nullptr, nullptr, -1.0f, true, true);
					}
				}
			}
		}
	}

	if (PreviousHour == 23 && TimeOfDay < 23.0f)
	{
		for (FFortTimeOfDayHitCallback& TimeOfDayHitCallback : TimeOfDayHitCallbacks)
		{
			TimeOfDayHitCallback.bBlockTriggeringThisCycle = false;
		}
	}

	for (int32 CallbackIndex = 0; CallbackIndex < TimeOfDayHitCallbacks.Num(); ++CallbackIndex)
	{
		FFortTimeOfDayHitCallback& TimeOfDayHitCallback = TimeOfDayHitCallbacks[CallbackIndex];
		if (TimeOfDay >= TimeOfDayHitCallback.TimeOfDay && !TimeOfDayHitCallback.bBlockTriggeringThisCycle)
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

	return bDayPhaseChanged;
}

void AFortTimeOfDayManager::UpdatePhaseLengths()
{
	for (uint8 Index = 0; Index < 4; ++Index)
	{
		const EFortDayPhase Phase = static_cast<EFortDayPhase>(Index);
		const EFortDayPhase NextPhase = static_cast<EFortDayPhase>((Index + 1) & 3);
		const float PhaseStart = GetTimePhaseBegins(Phase);
		const float NextPhaseStart = GetTimePhaseBegins(NextPhase);
		float PhaseLength = NextPhaseStart - PhaseStart;
		if (PhaseStart > NextPhaseStart)
		{
			const float Start = GetTimePhaseBegins(Phase);
			const float End = GetTimePhaseBegins(NextPhase);
			PhaseLength = End + (24.0f - Start);
		}
		FDayPhaseInfo& Settings = LightAndFogPhaseSettings[Index];
		Settings.PhaseLengthInHours = PhaseLength;
		Settings.TransitionInTimeInMinutes = PhaseLength * 60.0f * Settings.PercentageTransitionIn;
		Settings.TransitionOutTimeInMinutes = PhaseLength * 60.0f * Settings.PercentageTransitionOut;
		if (UFortDayPhaseInfoOverride* Override = LightAndFogPhaseSettingOverrides[Index])
		{
			FDayPhaseInfo& OverrideSettings = Override->DayPhaseInfo;
			OverrideSettings.PhaseLengthInHours = PhaseLength;
			OverrideSettings.TransitionInTimeInMinutes = PhaseLength * 60.0f * OverrideSettings.PercentageTransitionIn;
			OverrideSettings.TransitionOutTimeInMinutes = PhaseLength * 60.0f * OverrideSettings.PercentageTransitionOut;
		}
	}
#if WITH_EDITORONLY_DATA
	CurrentTimeOfDayEditingInHours = GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing);
#endif
}

const FDayPhaseInfo& AFortTimeOfDayManager::GetLightAndFogPhaseSettings(EFortDayPhase DayPhase) const
{
	if (EnabledVolumeInhibitors.Num() > 0 || EnabledGlobalInhibitors.Num() > 0)
	{
		return LightAndFogPhaseSettings[1];
	}
	return GetLightAndFogPhaseSettingsIgnoringInhibitors(DayPhase);
}

const FDayPhaseInfo& AFortTimeOfDayManager::GetLightAndFogPhaseSettingsIgnoringInhibitors(EFortDayPhase DayPhase) const
{
	const uint8 Index = static_cast<uint8>(DayPhase);
	if (const UFortDayPhaseInfoOverride* Override = LightAndFogPhaseSettingOverrides[Index])
	{
		return Override->DayPhaseInfo;
	}
	return LightAndFogPhaseSettings[Index];
}

float AFortTimeOfDayManager::GetTimePhaseBegins(EFortDayPhase DayPhase) const
{
	if (static_cast<uint8>(DayPhase) < 4)
	{
		return GetLightAndFogPhaseSettingsIgnoringInhibitors(DayPhase).TimePhaseBegins;
	}
	UE_LOG(LogFortDayNight, Warning, TEXT("Invalid day phase in AFortTimeOfDayManager::GetTimePhaseBegins()"));
	return 0.0f;
}

float AFortTimeOfDayManager::GetTimeAtMiddleOfDayPhase(EFortDayPhase DayPhase) const
{
	if (static_cast<uint8>(DayPhase) < 4)
	{
		const FDayPhaseInfo& Settings = GetLightAndFogPhaseSettingsIgnoringInhibitors(DayPhase);
		float Result = ((1.0f - Settings.PercentageTransitionOut + Settings.PercentageTransitionIn) * Settings.PhaseLengthInHours) * 0.5f + Settings.TimePhaseBegins;
		if (Result >= 24.0f)
		{
			Result -= 24.0f;
		}
		return Result;
	}
	UE_LOG(LogFortDayNight, Warning, TEXT("Invalid day phase in AFortTimeOfDayManager::GetTimePhaseBegins()"));
	return 0.0f;
}

float AFortTimeOfDayManager::GetFloatHoursUntilDayPhase(EFortDayPhase DayPhase) const
{
	const float PhaseStart = GetTimePhaseBegins(DayPhase);
	return TimeOfDay > PhaseStart ? (24.0f - TimeOfDay) + PhaseStart : PhaseStart - TimeOfDay;
}

void AFortTimeOfDayManager::CalculatePhaseBlend(EFortDayPhase& FromPhase, EFortDayPhase& ToPhase, float& BlendPercent) const
{
	const EFortDayPhase Phase = CurrentDayNightPhase;
	const EFortDayPhase NextPhase = static_cast<EFortDayPhase>((static_cast<uint8>(Phase) + 1) & 3);
	const FDayPhaseInfo& PhaseSettings = GetLightAndFogPhaseSettingsIgnoringInhibitors(Phase);
	float TransitionInEnd = PhaseSettings.PercentageTransitionIn * PhaseSettings.PhaseLengthInHours + GetTimePhaseBegins(Phase);
	if (TimeOfDay < GetTimePhaseBegins(Phase))
	{
		TransitionInEnd -= 24.0f;
	}
	if (TimeOfDay >= TransitionInEnd)
	{
		float TransitionOutStart = GetTimePhaseBegins(NextPhase) - PhaseSettings.PercentageTransitionOut * PhaseSettings.PhaseLengthInHours;
		if (GetTimePhaseBegins(Phase) <= TimeOfDay)
		{
			if (TransitionOutStart < GetTimePhaseBegins(Phase))
			{
				TransitionOutStart += 24.0f;
			}
		}
		else if (TransitionOutStart >= GetTimePhaseBegins(Phase))
		{
			TransitionOutStart -= 24.0f;
		}
		if (TransitionOutStart <= TimeOfDay)
		{
			FromPhase = Phase;
			ToPhase = NextPhase;
		}
		else
		{
			FromPhase = Phase;
			ToPhase = Phase;
		}
	}
	else
	{
		FromPhase = static_cast<EFortDayPhase>((static_cast<uint8>(Phase) + 3) & 3);
		ToPhase = Phase;
	}
	if (FromPhase != ToPhase)
	{
		const FDayPhaseInfo& FromSettings = GetLightAndFogPhaseSettingsIgnoringInhibitors(FromPhase);
		const FDayPhaseInfo& ToSettings = GetLightAndFogPhaseSettingsIgnoringInhibitors(ToPhase);
		const float OutDuration = FromSettings.PercentageTransitionOut * FromSettings.PhaseLengthInHours;
		const float Duration = ToSettings.PercentageTransitionIn * ToSettings.PhaseLengthInHours + OutDuration;
		if (Duration == 0.0f)
		{
			FromPhase = ToPhase;
		}
		else
		{
			float Start = GetTimePhaseBegins(ToPhase) - OutDuration;
			if (Start < GetTimePhaseBegins(FromPhase) && GetTimePhaseBegins(FromPhase) < TimeOfDay)
			{
				Start += 24.0f;
			}
			float Elapsed = TimeOfDay - Start;
			if (Elapsed < 0.0f)
			{
				Elapsed = 24.0f - Start + TimeOfDay;
			}
			const float Fraction = FMath::Min(Elapsed / Duration, 1.0f);
			BlendPercent = Fraction * Fraction * 3.0f - 2.0f * Fraction * Fraction * Fraction;
		}
	}
}

void AFortTimeOfDayManager::SetHeightFogEnabled(bool bEnabled)
{
	if (ActiveHeightFogComponent)
	{
		ActiveHeightFogComponent->SetVisibility(bEnabled, true);
		if (bHeightFogEnabled != bEnabled)
		{
			bHeightFogEnabled = bEnabled;
			FlushNetDormancy();
		}
	}
}

void AFortTimeOfDayManager::UpdateElementalCharValues(const FElementalCharValues& Values)
{
	if (MaterialParameterCollectionInstance)
	{
		static const FName FireColor(TEXT("ElementalFireCharacterColor"));
		static const FName ElectricalEmissive(TEXT("ElementalElectricalCharacterEmissiveValue"));
		MaterialParameterCollectionInstance->SetVectorParameterValue(FireColor, Values.FireCharColor);
		MaterialParameterCollectionInstance->SetScalarParameterValue(ElectricalEmissive, Values.ElectricalCharEmissive);
	}
}

float AFortTimeOfDayManager::GetDayPhaseBlendWeight(EFortDayPhase Phase) const
{
	if (Phase == TransitionToPhase)
	{
		return Phase == TransitionFromPhase ? 1.0f : TransitionBlendPercent;
	}
	return Phase == TransitionFromPhase ? 1.0f - TransitionBlendPercent : 0.0f;
}

void AFortTimeOfDayManager::SetDirectionalLightColorMultiplier(float NewDirectionalLightColorMultiplier)
{
	DirectionalLightColorMultiplier = NewDirectionalLightColorMultiplier;
}

void AFortTimeOfDayManager::SetFogDirectionalInscatteringMultiplier(float NewFogDirectionalInscatteringMultiplier)
{
	FogDirectionalInscatteringMultiplier = NewFogDirectionalInscatteringMultiplier;
}

void AFortTimeOfDayManager::SetStormStrength(float NewStormStrength)
{
	StormStrength = NewStormStrength;
}

float AFortTimeOfDayManager::GetStormStrength() const
{
	return StormStrength;
}

void AFortTimeOfDayManager::ToggleDebugForceStormEffects()
{
	bDebugForceStormEffects = !bDebugForceStormEffects;
}

float AFortTimeOfDayManager::GetSafeZoneGamePhaseTimeRemaining() const
{
	return SafeZoneGamePhaseTimeRemaining;
}

void AFortTimeOfDayManager::SetRealTimeCaptureAndUpdateSkyCapture(bool bIsRealCaptureActive)
{
	SkyLightComp->bRealTimeCapture = bIsRealCaptureActive;
	SkyLightComp->RecaptureSky();
}

FExponentialHeightFogValues AFortTimeOfDayManager::MakeExponentialHeightFogValues(float FogDensity, float FogHeightFalloff, float FogMaxOpacity, float StartDistance, float DirectionalInscatteringExponent, float DirectionalInscatteringStartDistance, FLinearColor DirectionalInscatteringColor, FLinearColor FogInscatteringColor, float VolumetricFogScatteringDistribution, float VolumetricFogExtinctionScale, float VolumetricFogDistance)
{
	FExponentialHeightFogValues Values;
	Values.FogDensity = FogDensity;
	Values.FogHeightFalloff = FogHeightFalloff;
	Values.FogMaxOpacity = FogMaxOpacity;
	Values.StartDistance = StartDistance;
	Values.DirectionalInscatteringExponent = DirectionalInscatteringExponent;
	Values.DirectionalInscatteringStartDistance = DirectionalInscatteringStartDistance;
	Values.DirectionalInscatteringColor = DirectionalInscatteringColor;
	Values.FogInscatteringColor = FogInscatteringColor;
	Values.VolumetricFogScatteringDistribution = VolumetricFogScatteringDistribution;
	Values.VolumetricFogExtinctionScale = VolumetricFogExtinctionScale;
	Values.VolumetricFogDistance = VolumetricFogDistance;
	return Values;
}

void AFortTimeOfDayManager::BreakExponentialHeightFogValues(FExponentialHeightFogValues HeightFogValues, float& FogDensity, float& FogHeightFalloff, float& FogMaxOpacity, float& StartDistance, float& DirectionalInscatteringExponent, float& DirectionalInscatteringStartDistance, FLinearColor& DirectionalInscatteringColor, FLinearColor& FogInscatteringColor, float& VolumetricFogScatteringDistribution, float& VolumetricFogExtinctionScale, float& VolumetricFogDistance)
{
	FogDensity = HeightFogValues.FogDensity;
	FogHeightFalloff = HeightFogValues.FogHeightFalloff;
	FogMaxOpacity = HeightFogValues.FogMaxOpacity;
	StartDistance = HeightFogValues.StartDistance;
	DirectionalInscatteringExponent = HeightFogValues.DirectionalInscatteringExponent;
	DirectionalInscatteringStartDistance = HeightFogValues.DirectionalInscatteringStartDistance;
	DirectionalInscatteringColor = HeightFogValues.DirectionalInscatteringColor;
	FogInscatteringColor = HeightFogValues.FogInscatteringColor;
	VolumetricFogScatteringDistribution = HeightFogValues.VolumetricFogScatteringDistribution;
	VolumetricFogExtinctionScale = HeightFogValues.VolumetricFogExtinctionScale;
	VolumetricFogDistance = HeightFogValues.VolumetricFogDistance;
}

void AFortTimeOfDayManager::UpdateThreatClouds(const FThreatCloudValues& Values)
{
	if (MaterialParameterCollectionInstance)
	{
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_BottomEmissive"), Values.CloudActivated.BottomEmissive);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_TopEmissive"), Values.CloudActivated.TopEmissive);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_BottomLightning"), Values.CloudActivated.BottomLightning);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_TopLightning"), Values.CloudActivated.TopLightning);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_InternalColor"), Values.CloudActivated.InternalColor);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_BottomEmissive_deactivated"), Values.CloudDeactivated.BottomEmissive);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_TopEmissive_deactivated"), Values.CloudDeactivated.TopEmissive);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_BottomLightning_deactivated"), Values.CloudDeactivated.BottomLightning);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_TopLightning_deactivated"), Values.CloudDeactivated.TopLightning);
		MaterialParameterCollectionInstance->SetVectorParameterValue(TEXT("ThreatCloud_InternalColor_deactivated"), Values.CloudDeactivated.InternalColor);
	}
}

void AFortTimeOfDayManager::UpdateThreatCloudsForTimeOfDay(const FThreatCloudValues& Prev, const FThreatCloudValues& Next, float Alpha)
{
	FThreatCloudValues Values;
	Values.CloudActivated.BottomEmissive = FMath::Lerp(Prev.CloudActivated.BottomEmissive, Next.CloudActivated.BottomEmissive, Alpha);
	Values.CloudActivated.TopEmissive = FMath::Lerp(Prev.CloudActivated.TopEmissive, Next.CloudActivated.TopEmissive, Alpha);
	Values.CloudActivated.BottomLightning = FMath::Lerp(Prev.CloudActivated.BottomLightning, Next.CloudActivated.BottomLightning, Alpha);
	Values.CloudActivated.TopLightning = FMath::Lerp(Prev.CloudActivated.TopLightning, Next.CloudActivated.TopLightning, Alpha);
	Values.CloudActivated.InternalColor = FMath::Lerp(Prev.CloudActivated.InternalColor, Next.CloudActivated.InternalColor, Alpha);
	Values.CloudDeactivated.BottomEmissive = FMath::Lerp(Prev.CloudDeactivated.BottomEmissive, Next.CloudDeactivated.BottomEmissive, Alpha);
	Values.CloudDeactivated.TopEmissive = FMath::Lerp(Prev.CloudDeactivated.TopEmissive, Next.CloudDeactivated.TopEmissive, Alpha);
	Values.CloudDeactivated.BottomLightning = FMath::Lerp(Prev.CloudDeactivated.BottomLightning, Next.CloudDeactivated.BottomLightning, Alpha);
	Values.CloudDeactivated.TopLightning = FMath::Lerp(Prev.CloudDeactivated.TopLightning, Next.CloudDeactivated.TopLightning, Alpha);
	Values.CloudDeactivated.InternalColor = FMath::Lerp(Prev.CloudDeactivated.InternalColor, Next.CloudDeactivated.InternalColor, Alpha);
	UpdateThreatClouds(Values);
}


float AFortTimeOfDayManager::CalculateSunBlend(float InTimeOfDay) const
{
	uint8 FirstPhase = 0;
	uint8 LastPhase = 3;
	for (uint8 Index = 0; Index < 4; ++Index)
	{
		const FDayPhaseInfo& Settings = GetLightAndFogPhaseSettingsIgnoringInhibitors(static_cast<EFortDayPhase>(Index));
		if (Settings.TimePhaseBegins < GetLightAndFogPhaseSettingsIgnoringInhibitors(static_cast<EFortDayPhase>(FirstPhase)).TimePhaseBegins)
		{
			FirstPhase = Index;
		}
		if (GetLightAndFogPhaseSettingsIgnoringInhibitors(static_cast<EFortDayPhase>(LastPhase)).TimePhaseBegins < Settings.TimePhaseBegins)
		{
			LastPhase = Index;
		}
	}
	const float FirstStart = GetTimePhaseBegins(static_cast<EFortDayPhase>(FirstPhase));
	const float LastStart = GetTimePhaseBegins(static_cast<EFortDayPhase>(LastPhase));
	if (InTimeOfDay < FirstStart || InTimeOfDay >= LastStart)
	{
		const float LastLength = GetLightAndFogPhaseSettingsIgnoringInhibitors(static_cast<EFortDayPhase>(LastPhase)).PhaseLengthInHours;
		if (LastLength <= 0.0f)
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("Last phase has zero duration!"));
			return 0.0f;
		}
		if (InTimeOfDay >= FirstStart)
		{
			return 1.0f - (InTimeOfDay - LastStart) / LastLength;
		}
		return 1.0f - ((24.0f - LastStart) + InTimeOfDay) / LastLength;
	}
	const float OtherLength = 24.0f - GetLightAndFogPhaseSettingsIgnoringInhibitors(static_cast<EFortDayPhase>(LastPhase)).PhaseLengthInHours;
	if (OtherLength <= 0.0f)
	{
		UE_LOG(LogFortDayNight, Warning, TEXT("All phases OTHER than last phase have zero duration!"));
		return 1.0f;
	}
	const float Fraction = (InTimeOfDay - FirstStart) / OtherLength;
	const float Contrast = FMath::Clamp(1.0f - DaylightRotationRateGain, 0.0f, 1.0f);
	const float Doubled = Fraction + Fraction;
	if (Fraction >= 0.5f)
	{
		const float Inverse = 1.0f - (Doubled - 1.0f);
		return (((Doubled - 1.0f) / (((Inverse / (1.0f - Contrast)) - (Inverse + Inverse)) + 1.0f)) + 1.0f) * 0.5f;
	}
	const float Inverse = 1.0f - Doubled;
	return (Doubled / (((Inverse / Contrast) - (Inverse + Inverse)) + 1.0f)) * 0.5f;
}

FQuat AFortTimeOfDayManager::CalculateDirectionalLightQuat(float InTimeOfDay) const
{
#if WITH_EDITORONLY_DATA
	if (bUseOverrideLightAngle)
	{
		return OverrideLightAngle.Quaternion().GetNormalized();
	}
#endif
	const float Blend = CalculateSunBlend(InTimeOfDay);
	return FQuat::Slerp_NotNormalized(SunriseDirectionalLightRotation.Quaternion(), SunsetDirectionalLightRotation.Quaternion(), Blend).GetNormalized();
}

bool AFortTimeOfDayManager::DirectionalLightNeedsUpdate(const FDirectionalLightValues& Values) const
{
	if (FMath::Abs(DirectionalLightComponent->Intensity - Values.Brightness) > 0.0001f)
	{
		return true;
	}
	if (FMath::Abs(DirectionalLightComponent->VolumetricScatteringIntensity - Values.VolumetricScatteringIntensity) > 0.0001f)
	{
		return true;
	}
	const FQuat CurrentQuat = DirectionalLightComponent->GetRelativeRotationCache().RotatorToQuat_ReadOnly(DirectionalLightComponent->GetRelativeRotation());
	if (!CurrentQuat.Equals(DirectionalLightQuat, 0.0001))
	{
		return true;
	}
	return DirectionalLightComponent->LightColor.DWColor() != Values.LightColor.DWColor();
}

void AFortTimeOfDayManager::ProcessDirectionalLightColor(FDirectionalLightValues& Values)
{
	CurrentTimeOfDayDirectionalLightColor = FLinearColor(Values.LightColor) * Values.Brightness;
	if (MaterialParameterCollectionInstance)
	{
		static const FName SunLightColorWithoutLightningFlashes(TEXT("SunLightColorWithoutLightningFlashes"));
		MaterialParameterCollectionInstance->SetVectorParameterValue(SunLightColorWithoutLightningFlashes, CurrentTimeOfDayDirectionalLightColor);
	}
	if (bUseStormValues)
	{
		CurrentTimeOfDayDirectionalLightColor.R = (StormLightColor.R - CurrentTimeOfDayDirectionalLightColor.R) * StormStrength + CurrentTimeOfDayDirectionalLightColor.R;
		CurrentTimeOfDayDirectionalLightColor.G = (StormLightColor.G - CurrentTimeOfDayDirectionalLightColor.G) * StormStrength + CurrentTimeOfDayDirectionalLightColor.G;
		CurrentTimeOfDayDirectionalLightColor.B = (StormLightColor.B - CurrentTimeOfDayDirectionalLightColor.B) * StormStrength + CurrentTimeOfDayDirectionalLightColor.B;
		CurrentTimeOfDayDirectionalLightColor.A = (StormLightColor.A - CurrentTimeOfDayDirectionalLightColor.A) * StormStrength + CurrentTimeOfDayDirectionalLightColor.A;
	}
	CurrentTimeOfDayDirectionalLightColor = CurrentTimeOfDayDirectionalLightColor * DirectionalLightColorMultiplier;
	if (!IsTemplate())
	{
		OnUpdateDirectionalLightForTimeOfDay(CurrentTimeOfDayDirectionalLightColor);
	}
	const float MaxChannel = FMath::Max(FMath::Max(CurrentTimeOfDayDirectionalLightColor.G, CurrentTimeOfDayDirectionalLightColor.R), CurrentTimeOfDayDirectionalLightColor.B);
	Values.Brightness = MaxChannel;
	Values.LightColor = (CurrentTimeOfDayDirectionalLightColor * (1.0f / MaxChannel)).ToFColor(true);
}

void AFortTimeOfDayManager::ApplyDirectionalLightValues(FDirectionalLightValues& Values, bool bInEditor, float DeltaTime, float InTimeOfDay)
{
	if (DirectOverrides.bOverrideLightIntensity)
	{
		Values.Brightness = DirectOverrides.OverriddenLightIntensity;
	}
	if (DirectOverrides.bOverrideLightColor)
	{
		Values.LightColor = DirectOverrides.OverriddenLightColor.ToFColor(true);
	}
	DirectionalLightQuat = CalculateDirectionalLightQuat(InTimeOfDay);
	ProcessDirectionalLightColor(Values);
	if (WeatherComponent)
	{
		WeatherComponent->ModifyDirectionalLightValues(Values, TimeOfDay);
	}
	if (DirectionalLightNeedsUpdate(Values))
	{
		DirectionalLightComponent->Intensity = Values.Brightness;
		DirectionalLightComponent->VolumetricScatteringIntensity = Values.VolumetricScatteringIntensity;
		DirectionalLightComponent->LightColor = Values.LightColor;
		SetDirectionalLightComponentRotation(DirectionalLightQuat, bInEditor, DeltaTime);
		DirectionalLightComponent->UpdateColorAndBrightness();
	}
}

void AFortTimeOfDayManager::UpdateDirectionalLight(const FDirectionalLightValues& InValues, bool bInEditor, float DeltaTime)
{
	if (DirectionalLightComponent)
	{
		FDirectionalLightValues Values = InValues;
		float InTimeOfDay = TimeOfDay;
#if WITH_EDITORONLY_DATA
		if (bInEditor)
		{
			InTimeOfDay = GetTimeAtMiddleOfDayPhase(CurrentTimeOfDayEditing);
		}
#endif
		ApplyDirectionalLightValues(Values, bInEditor, DeltaTime, InTimeOfDay);
	}
	else
	{
		ensure(false);
		UE_LOG(LogFortDayNight, Warning, TEXT("Day Phase Handler's Directional Light Component isn't valid; cannot update directional light."));
	}
}

void AFortTimeOfDayManager::UpdateDirectionalLightForTimeOfDay(const FDirectionalLightValues& Prev, const FDirectionalLightValues& Next, float Alpha, float DeltaTime)
{
	if (DirectionalLightComponent)
	{
		FDirectionalLightValues Values;
		Values.Brightness = (Next.Brightness - Prev.Brightness) * Alpha + Prev.Brightness;
		Values.VolumetricScatteringIntensity = (Next.VolumetricScatteringIntensity - Prev.VolumetricScatteringIntensity) * Alpha + Prev.VolumetricScatteringIntensity;
		Values.LightColor.B = static_cast<uint8>(static_cast<int32>((static_cast<float>(Next.LightColor.B) - static_cast<float>(Prev.LightColor.B)) * Alpha + static_cast<float>(Prev.LightColor.B)));
		Values.LightColor.G = static_cast<uint8>(static_cast<int32>((static_cast<float>(Next.LightColor.G) - static_cast<float>(Prev.LightColor.G)) * Alpha + static_cast<float>(Prev.LightColor.G)));
		Values.LightColor.R = static_cast<uint8>(static_cast<int32>((static_cast<float>(Next.LightColor.R) - static_cast<float>(Prev.LightColor.R)) * Alpha + static_cast<float>(Prev.LightColor.R)));
		Values.LightColor.A = static_cast<uint8>(static_cast<int32>((static_cast<float>(Next.LightColor.A) - static_cast<float>(Prev.LightColor.A)) * Alpha + static_cast<float>(Prev.LightColor.A)));
		ApplyDirectionalLightValues(Values, false, DeltaTime, TimeOfDay);
	}
	else
	{
		static int32 NullLightLogCount = 0;
		if (UE_LOG_ACTIVE(LogFortDayNight, Log) && NullLightLogCount < 20)
		{
			UE_LOG(LogFortDayNight, Log, TEXT("Null DirectionalLightComponent in call to AFortTimeOfDayManager::UpdateDirectionalLightForTimeOfDay.  Manager: %s"), *GetName());
		}
		++NullLightLogCount;
	}
}

void AFortTimeOfDayManager::SetDirectionalLightComponentRotation(const FQuat& NewQuat, bool bInEditor, float DeltaTime)
{
	if (bInEditor || CVarTODDirectionalLightUpdateRate.GetValueOnGameThread() <= 0.0f || DeltaTime <= 0.0f)
	{
		DirectionalLightComponent->SetWorldRotation(NewQuat, false, nullptr, ETeleportType::None);
		return;
	}
	DirectionalLightRotationUpdateTimeRemaining -= DeltaTime;
	if (DirectionalLightRotationUpdateTimeRemaining <= 0.0f)
	{
		DirectionalLightRotationUpdateTimeRemaining = CVarTODDirectionalLightUpdateRate.GetValueOnGameThread();
		TargetDirectionalLightQuat = NewQuat;
	}
	const FQuat CurrentQuat = DirectionalLightComponent->GetRelativeRotationCache().RotatorToQuat_ReadOnly(DirectionalLightComponent->GetRelativeRotation());
	if (!CurrentQuat.Equals(TargetDirectionalLightQuat, 0.0001))
	{
		FQuat ResultQuat = TargetDirectionalLightQuat;
		const float InterpSpeed = CVarTODDirectionalLightInterpSpeed.GetValueOnGameThread();
		if (InterpSpeed > 0.0f)
		{
			ResultQuat = UKismetMathLibrary::Quat_Slerp(CurrentQuat, TargetDirectionalLightQuat, FMath::Clamp(InterpSpeed * DeltaTime, 0.0f, 1.0f)).GetNormalized();
		}
		DirectionalLightComponent->SetWorldRotation(ResultQuat, false, nullptr, ETeleportType::None);
	}
}

void AFortTimeOfDayManager::PositionTheSunAndMoonModels(float InTimeOfDay)
{
	if (IsLightingSkippedForServer(this) || GetNetMode() == NM_DedicatedServer || !IsVisible())
	{
		return;
	}
	const float SunBlend = CalculateSunBlend(InTimeOfDay);
	const float SunriseAlpha = FMath::Clamp((0.5f - SunBlend) * 2.0f, 0.0f, 1.0f);
	const float SunsetAlpha = FMath::Clamp((SunBlend - 0.5f) + SunBlend - 0.5f, 0.0f, 1.0f);
	const FQuat SunriseLightQuat = SunriseDirectionalLightRotation.Quaternion();
	const FQuat SunriseSun = UKismetMathLibrary::Quat_Slerp(SunriseLightQuat, SunriseSunObjectRotation.Quaternion(), SunriseAlpha).GetNormalized();
	const FQuat SunriseAtmosphere = UKismetMathLibrary::Quat_Slerp(SunriseLightQuat, SunriseSkyAtmosphereRotation.Quaternion(), SunriseAlpha).GetNormalized();
	const FQuat SunsetLightQuat = SunsetDirectionalLightRotation.Quaternion();
	const FQuat SunsetSun = FQuat::Slerp_NotNormalized(SunsetLightQuat, SunsetSunObjectRotation.Quaternion(), SunsetAlpha).GetNormalized();
	const FQuat SunsetAtmosphere = FQuat::Slerp_NotNormalized(SunsetLightQuat, SunsetSkyAtmosphereRotation.Quaternion(), SunsetAlpha).GetNormalized();
	const FRotator SunRotation = FQuat::Slerp_NotNormalized(SunriseSun, SunsetSun, SunBlend).GetNormalized().Rotator();
	const FRotator AtmosphereRotation = FQuat::Slerp_NotNormalized(SunriseAtmosphere, SunsetAtmosphere, SunBlend).GetNormalized().Rotator();
	const FVector SunDirection = -SunRotation.Vector();
	const FVector AtmosphereDirection = -AtmosphereRotation.Vector();
	const FVector SunPosition = SunDirection * DistanceToSunOrMoon;
	if (SunOrMoonMeshComp)
	{
		SunOrMoonMeshComp->SetWorldLocationAndRotation(SunPosition, SunDirection.Rotation());
	}
	if (MaterialParameterCollectionInstance)
	{
		static const FName SunlightDirectionalVector(TEXT("SunlightDirectionalVector"));
		static const FName SunAndMoonModelDirectionalVector(TEXT("SunAndMoonModelDirectionalVector"));
		static const FName SunAndMoonAtmosphereDirectionalVector(TEXT("SunAndMoonAtmosphereDirectionalVector"));
		static const FName SunAndMoonModelWorldPosition(TEXT("SunAndMoonModelWorldPosition"));
		MaterialParameterCollectionInstance->SetVectorParameterValue(SunlightDirectionalVector, UKismetMathLibrary::Conv_VectorToLinearColor(SunDirection));
		MaterialParameterCollectionInstance->SetVectorParameterValue(SunAndMoonModelDirectionalVector, UKismetMathLibrary::Conv_VectorToLinearColor(SunDirection));
		MaterialParameterCollectionInstance->SetVectorParameterValue(SunAndMoonAtmosphereDirectionalVector, UKismetMathLibrary::Conv_VectorToLinearColor(AtmosphereDirection));
		MaterialParameterCollectionInstance->SetVectorParameterValue(SunAndMoonModelWorldPosition, UKismetMathLibrary::Conv_VectorToLinearColor(SunPosition));
	}
	if (DirectionalLightComponent)
	{
		DirectionalLightComponent->SetLightShaftOverrideDirection(SunDirection * -1.0);
	}
	else
	{
		static int32 NullLightLogCount = 0;
		if (UE_LOG_ACTIVE(LogFortDayNight, Log) && NullLightLogCount < 20)
		{
			UE_LOG(LogFortDayNight, Log, TEXT("Null DirectionalLightComponent in call to AFortTimeOfDayManager::PositionTheSunAndMoonModels.  Manager: %s"), *GetName());
		}
		++NullLightLogCount;
	}
}

static void SampleAltitudeAdjustments(const TArray<FCameraAltitudeAdjustments>& Adjustments, float Altitude, float& OutDensity, float& OutFalloff, float& OutZOffset)
{
	OutDensity = 0.0f;
	OutFalloff = 0.0f;
	OutZOffset = 0.0f;
	if (Adjustments.Num() == 0)
	{
		return;
	}
	int32 UpperIndex = 0;
	for (int32 Index = 0; Index < Adjustments.Num(); ++Index)
	{
		if (Altitude > Adjustments[Index].Altitude)
		{
			break;
		}
		++UpperIndex;
	}
	const FCameraAltitudeAdjustments& Upper = Adjustments[FMath::Min(UpperIndex, Adjustments.Num() - 1)];
	const FCameraAltitudeAdjustments& Lower = Adjustments[FMath::Max(UpperIndex - 1, 0)];
	float Fraction = 0.0f;
	if (Altitude - Upper.Altitude != 0.0f)
	{
		Fraction = FMath::Clamp((Altitude - Upper.Altitude) / (Lower.Altitude - Upper.Altitude), 0.0f, 1.0f);
	}
	OutDensity = (Lower.FogDensity - Upper.FogDensity) * Fraction + Upper.FogDensity;
	OutFalloff = (Lower.FogHeightFalloff - Upper.FogHeightFalloff) * Fraction + Upper.FogHeightFalloff;
	OutZOffset = (Lower.HeightFogZOffset - Upper.HeightFogZOffset) * Fraction + Upper.HeightFogZOffset;
}

void AFortTimeOfDayManager::ApplyAltitudeAdjustments(float Altitude, const TArray<FCameraAltitudeAdjustments>& BaseAdjustments, const TArray<FCameraAltitudeAdjustments>& ActiveAdjustments, float& InOutDensity, float& InOutFalloff, float& InOutZOffset) const
{
	if (BaseAdjustments.Num() == 0 && ActiveAdjustments.Num() == 0)
	{
		return;
	}
	float Density;
	float Falloff;
	float ZOffset;
	if (bBlendingInLightAndFogOverrides || bBlendingOutLightAndFogOverrides)
	{
		float BaseDensity;
		float BaseFalloff;
		float BaseZOffset;
		float ActiveDensity;
		float ActiveFalloff;
		float ActiveZOffset;
		SampleAltitudeAdjustments(BaseAdjustments, Altitude, BaseDensity, BaseFalloff, BaseZOffset);
		SampleAltitudeAdjustments(ActiveAdjustments, Altitude, ActiveDensity, ActiveFalloff, ActiveZOffset);
		Density = (ActiveDensity - BaseDensity) * CurrentLightAndFogBlendValue + BaseDensity;
		Falloff = (ActiveFalloff - BaseFalloff) * CurrentLightAndFogBlendValue + BaseFalloff;
		ZOffset = (ActiveZOffset - BaseZOffset) * CurrentLightAndFogBlendValue + BaseZOffset;
	}
	else
	{
		if (ActiveAdjustments.Num() <= 0)
		{
			return;
		}
		SampleAltitudeAdjustments(ActiveAdjustments, Altitude, Density, Falloff, ZOffset);
	}
	FCameraAltitudeAdjustments Result;
	Result.Altitude = Density + InOutDensity;
	Result.FogHeightFalloff = Falloff + InOutFalloff;
	Result.HeightFogZOffset = ZOffset + InOutZOffset;
	Result.FogDensity = 0.0f;
	InOutDensity = Result.Altitude;
	InOutFalloff = Result.FogHeightFalloff;
	InOutZOffset = Result.HeightFogZOffset;
	if (WeatherComponent)
	{
		WeatherComponent->ModifyHeightFogAltitude(Result, TimeOfDay);
		InOutDensity = Result.Altitude;
		InOutFalloff = Result.FogHeightFalloff;
		InOutZOffset = Result.HeightFogZOffset;
	}
}

bool AFortTimeOfDayManager::HeightFogNeedsUpdate(const FExponentialHeightFogValues& Values) const
{
	const UExponentialHeightFogComponent* Fog = ActiveHeightFogComponent;
	return FMath::Abs(Fog->FogDensity - Values.FogDensity) > 0.0001f
		|| FMath::Abs(Fog->FogHeightFalloff - Values.FogHeightFalloff) > 0.0001f
		|| FMath::Abs(Fog->FogMaxOpacity - Values.FogMaxOpacity) > 0.0001f
		|| FMath::Abs(Fog->StartDistance - Values.StartDistance) > 0.0001f
		|| FMath::Abs(Fog->DirectionalInscatteringExponent - Values.DirectionalInscatteringExponent) > 0.0001f
		|| FMath::Abs(Fog->DirectionalInscatteringStartDistance - Values.DirectionalInscatteringStartDistance) > 0.0001f
		|| Fog->FogInscatteringLuminance != Values.FogInscatteringColor
		|| Fog->DirectionalInscatteringLuminance != Values.DirectionalInscatteringColor
		|| FMath::Abs(Fog->VolumetricFogScatteringDistribution - Values.VolumetricFogScatteringDistribution) > 0.0001f
		|| Fog->VolumetricFogAlbedo != Values.VolumetricFogAlbedo.ToFColor(true)
		|| FMath::Abs(Fog->VolumetricFogExtinctionScale - Values.VolumetricFogExtinctionScale) > 0.0001f
		|| FMath::Abs(Fog->VolumetricFogDistance - Values.VolumetricFogDistance) > 0.0001f
		|| FMath::Abs(Fog->SecondFogData.FogDensity - Values.SecondFogData.FogDensity) > 0.0001f
		|| FMath::Abs(Fog->SecondFogData.FogHeightFalloff - Values.SecondFogData.FogHeightFalloff) > 0.0001f
		|| FMath::Abs(Fog->SecondFogData.FogHeightOffset - Values.SecondFogData.FogHeightOffset) > 0.0001f;
}

void AFortTimeOfDayManager::UpdateHeightFog(const FExponentialHeightFogValues& Values)
{
	if (!ActiveHeightFogComponent)
	{
		return;
	}
	CurrentTimeOfDayFogValues = Values;
	if (WeatherComponent)
	{
		WeatherComponent->ModifyExponentialHeightFogValues(CurrentTimeOfDayFogValues, TimeOfDay);
	}
	FVector CameraLocation = FVector::ZeroVector;
	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (PlayerController->PlayerCameraManager)
		{
			CameraLocation = PlayerController->PlayerCameraManager->GetCameraLocation();
		}
	}
	float FogZ = HeightFogZOffset;
	if (bBaseHeightFogOnAltitude)
	{
		FogZ += CameraLocation.Z;
	}
	const float Altitude = CameraLocation.Z;
	const UFortDayPhaseInfoOverride* PhaseOverride = LightAndFogPhaseSettingOverrides[static_cast<uint8>(CurrentDayNightPhase)];
	const TArray<FCameraAltitudeAdjustments>& ActiveFirst = (PhaseOverride && PhaseOverride->bUseAltitudeAdjustmentsOverride) ? PhaseOverride->AltitudeAdjustments : AltitudeAdjustments;
	ApplyAltitudeAdjustments(Altitude, AltitudeAdjustments, ActiveFirst, CurrentTimeOfDayFogValues.FogDensity, CurrentTimeOfDayFogValues.FogHeightFalloff, FogZ);
	const TArray<FCameraAltitudeAdjustments>& ActiveSecond = (PhaseOverride && PhaseOverride->bUseAltitudeAdjustmentsForSecondFogOverride) ? PhaseOverride->AltitudeAdjustmentsForSecondFog : AltitudeAdjustmentsForSecondFog;
	ApplyAltitudeAdjustments(Altitude, AltitudeAdjustmentsForSecondFog, ActiveSecond, CurrentTimeOfDayFogValues.SecondFogData.FogDensity, CurrentTimeOfDayFogValues.SecondFogData.FogHeightFalloff, CurrentTimeOfDayFogValues.SecondFogData.FogHeightOffset);
	const FVector FogLocation = ActiveHeightFogComponent->GetRelativeLocation();
	if (FMath::Abs(FogLocation.Z - FogZ) > 0.00000001)
	{
		ActiveHeightFogComponent->SetRelativeLocation(FVector(FogLocation.X, FogLocation.Y, FogZ), false, nullptr, ETeleportType::None);
	}
	const bool bHasInhibitors = EnabledVolumeInhibitors.Num() > 0 || EnabledGlobalInhibitors.Num() > 0;
	FExponentialHeightFogValues& Current = CurrentTimeOfDayFogValues;
	if (DirectOverrides.bOverrideFogDensity || bHasInhibitors)
	{
		Current.FogDensity = GetDirectOverrideFogDensity();
		Current.FogMaxOpacity = 1.0f;
	}
	if (DirectOverrides.bOverrideFogStartDistance || bHasInhibitors)
	{
		Current.StartDistance = GetDirectOverrideFogStartDistance();
	}
	if (DirectOverrides.bOverrideFogColor || bHasInhibitors)
	{
		Current.DirectionalInscatteringColor = GetDirectOverrideFogColor();
		Current.FogInscatteringColor = GetDirectOverrideFogColor();
		Current.VolumetricFogAlbedo = GetDirectOverrideFogColor();
	}
	if (bUseStormValues && StormStrength > 0.0f)
	{
		Current.FogDensity = (StormFogValues.FogDensity - Current.FogDensity) * StormStrength + Current.FogDensity;
		Current.FogMaxOpacity = (StormFogValues.FogMaxOpacity - Current.FogMaxOpacity) * StormStrength + Current.FogMaxOpacity;
		Current.StartDistance = (StormFogValues.StartDistance - Current.StartDistance) * StormStrength + Current.StartDistance;
		Current.DirectionalInscatteringColor.R = (StormFogValues.DirectionalInscatteringColor.R - Current.DirectionalInscatteringColor.R) * StormStrength + Current.DirectionalInscatteringColor.R;
		Current.DirectionalInscatteringColor.G = (StormFogValues.DirectionalInscatteringColor.G - Current.DirectionalInscatteringColor.G) * StormStrength + Current.DirectionalInscatteringColor.G;
		Current.DirectionalInscatteringColor.B = (StormFogValues.DirectionalInscatteringColor.B - Current.DirectionalInscatteringColor.B) * StormStrength + Current.DirectionalInscatteringColor.B;
		Current.DirectionalInscatteringColor.A = (StormFogValues.DirectionalInscatteringColor.A - Current.DirectionalInscatteringColor.A) * StormStrength + Current.DirectionalInscatteringColor.A;
		Current.FogInscatteringColor.R = (StormFogValues.FogInscatteringColor.R - Current.FogInscatteringColor.R) * StormStrength + Current.FogInscatteringColor.R;
		Current.FogInscatteringColor.G = (StormFogValues.FogInscatteringColor.G - Current.FogInscatteringColor.G) * StormStrength + Current.FogInscatteringColor.G;
		Current.FogInscatteringColor.B = (StormFogValues.FogInscatteringColor.B - Current.FogInscatteringColor.B) * StormStrength + Current.FogInscatteringColor.B;
		Current.FogInscatteringColor.A = (StormFogValues.FogInscatteringColor.A - Current.FogInscatteringColor.A) * StormStrength + Current.FogInscatteringColor.A;
	}
	Current.DirectionalInscatteringColor = Current.DirectionalInscatteringColor * FogDirectionalInscatteringMultiplier;
	if (HeightFogNeedsUpdate(Current))
	{
		UExponentialHeightFogComponent* Fog = ActiveHeightFogComponent;
		Fog->FogDensity = Current.FogDensity;
		Fog->FogHeightFalloff = Current.FogHeightFalloff;
		Fog->FogMaxOpacity = Current.FogMaxOpacity;
		Fog->StartDistance = Current.StartDistance;
		Fog->DirectionalInscatteringExponent = Current.DirectionalInscatteringExponent;
		Fog->DirectionalInscatteringStartDistance = Current.DirectionalInscatteringStartDistance;
		Fog->FogInscatteringLuminance = Current.FogInscatteringColor;
		Fog->DirectionalInscatteringLuminance = Current.DirectionalInscatteringColor;
		Fog->VolumetricFogScatteringDistribution = Current.VolumetricFogScatteringDistribution;
		Fog->VolumetricFogAlbedo = Current.VolumetricFogAlbedo.ToFColor(true);
		Fog->VolumetricFogExtinctionScale = Current.VolumetricFogExtinctionScale;
		Fog->VolumetricFogDistance = Current.VolumetricFogDistance;
		Fog->SecondFogData = Current.SecondFogData;
		Fog->MarkRenderStateDirty();
		if (LogFogChanged != 0)
		{
			UE_LOG(LogFortDayNight, Verbose, TEXT("UpdateHeightFog-FogChanged(%p) Density(%f) StartDist(%f) Color(%f, %f, %f)"), this, Current.FogDensity, Current.StartDistance, Current.VolumetricFogAlbedo.R, Current.VolumetricFogAlbedo.G, Current.VolumetricFogAlbedo.B);
		}
	}
}

void AFortTimeOfDayManager::UpdateHeightFogForTimeOfDay(const FExponentialHeightFogValues& Prev, const FExponentialHeightFogValues& Next, float Alpha)
{
	if (!ActiveHeightFogComponent)
	{
		return;
	}
	FExponentialHeightFogValues Values;
	Values.FogDensity = (Next.FogDensity - Prev.FogDensity) * Alpha + Prev.FogDensity;
	Values.FogHeightFalloff = (Next.FogHeightFalloff - Prev.FogHeightFalloff) * Alpha + Prev.FogHeightFalloff;
	Values.FogMaxOpacity = (Next.FogMaxOpacity - Prev.FogMaxOpacity) * Alpha + Prev.FogMaxOpacity;
	Values.StartDistance = (Next.StartDistance - Prev.StartDistance) * Alpha + Prev.StartDistance;
	Values.DirectionalInscatteringExponent = (Next.DirectionalInscatteringExponent - Prev.DirectionalInscatteringExponent) * Alpha + Prev.DirectionalInscatteringExponent;
	Values.DirectionalInscatteringStartDistance = (Next.DirectionalInscatteringStartDistance - Prev.DirectionalInscatteringStartDistance) * Alpha + Prev.DirectionalInscatteringStartDistance;
	Values.DirectionalInscatteringColor = FMath::Lerp(Prev.DirectionalInscatteringColor, Next.DirectionalInscatteringColor, Alpha);
	Values.FogInscatteringColor = FMath::Lerp(Prev.FogInscatteringColor, Next.FogInscatteringColor, Alpha);
	Values.VolumetricFogScatteringDistribution = (Next.VolumetricFogScatteringDistribution - Prev.VolumetricFogScatteringDistribution) * Alpha + Prev.VolumetricFogScatteringDistribution;
	Values.VolumetricFogAlbedo = FMath::Lerp(Prev.VolumetricFogAlbedo, Next.VolumetricFogAlbedo, Alpha);
	Values.VolumetricFogExtinctionScale = (Next.VolumetricFogExtinctionScale - Prev.VolumetricFogExtinctionScale) * Alpha + Prev.VolumetricFogExtinctionScale;
	Values.VolumetricFogDistance = (Next.VolumetricFogDistance - Prev.VolumetricFogDistance) * Alpha + Prev.VolumetricFogDistance;
	Values.SecondFogData.FogDensity = (Next.SecondFogData.FogDensity - Prev.SecondFogData.FogDensity) * Alpha + Prev.SecondFogData.FogDensity;
	Values.SecondFogData.FogHeightFalloff = (Next.SecondFogData.FogHeightFalloff - Prev.SecondFogData.FogHeightFalloff) * Alpha + Prev.SecondFogData.FogHeightFalloff;
	Values.SecondFogData.FogHeightOffset = (Next.SecondFogData.FogHeightOffset - Prev.SecondFogData.FogHeightOffset) * Alpha + Prev.SecondFogData.FogHeightOffset;
	UpdateHeightFog(Values);
}

void AFortTimeOfDayManager::UpdateSkyLight(const FSkyLightValues& InValues, bool bUpdateCubemap)
{
	if (!SkyLightComp)
	{
		return;
	}
	FSkyLightValues Values = InValues;
	if (WeatherComponent)
	{
		WeatherComponent->ModifySkyLightValues(Values, TimeOfDay);
	}
	float Intensity = Values.SkyLightColor.A;
	if (DirectOverrides.bOverrideSkyLightIntensity)
	{
		Intensity = DirectOverrides.OverriddenSkyLightIntensity;
	}
	FLinearColor Color = Values.SkyLightColor;
	if (DirectOverrides.bOverrideSkyLightColor)
	{
		Color = DirectOverrides.OverriddenSkyLightColor;
	}
	Color.A = Intensity;
	SkyLightComp->SetLightColor(Color);
	SkyLightComp->SetIntensity(Intensity);
	SkyLightComp->SetOcclusionTint(Values.SkyLightOcclusionTint.ToFColor(true));
	SkyLightComp->SetMinOcclusion(Values.SkyLightMinOcclusion);
	SkyLightComp->SetVolumetricScatteringIntensity(Values.VolumetricScatteringIntensity);
	if (bUsePerDayPhaseSkylightCubemaps && bUpdateCubemap)
	{
		if (Values.Cubemap)
		{
			UTextureCube* Source = Values.Cubemap;
			UTextureCube* Destination = Values.Cubemap;
			if (DirectOverrides.bOverrideTODMSkylightCubemap)
			{
				Source = OverrideCubemap;
				Destination = OverrideCubemap;
			}
			SkyLightComp->SetCubemapBlend(Source, Destination, 0.0f);
		}
		else
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("UpdateSkyLight: bUsePerDayPhaseSkylightCubemaps is set, but no Cubemap is specified in the sky light values.  Either uncheck the flag or specify a cubemap.  ToDM: (%s)!"), *GetName());
		}
	}
	if (MaterialParameterCollectionInstance)
	{
		static const FName SkyLightColorAndIntensity(TEXT("SkyLightColorAndIntensity"));
		MaterialParameterCollectionInstance->SetVectorParameterValue(SkyLightColorAndIntensity, Color);
	}
}

void AFortTimeOfDayManager::UpdateSkyLightForTimeOfDay(const FSkyLightValues& Prev, const FSkyLightValues& Next, float Alpha)
{
	FSkyLightValues Values;
	Values.SkyLightColor = FMath::Lerp(Prev.SkyLightColor, Next.SkyLightColor, Alpha);
	Values.SkyLightOcclusionTint = FMath::Lerp(Prev.SkyLightOcclusionTint, Next.SkyLightOcclusionTint, Alpha);
	Values.SkyLightMinOcclusion = Prev.SkyLightMinOcclusion + (Next.SkyLightMinOcclusion - Prev.SkyLightMinOcclusion) * Alpha;
	Values.VolumetricScatteringIntensity = (Next.VolumetricScatteringIntensity - Prev.VolumetricScatteringIntensity) * Alpha + Prev.VolumetricScatteringIntensity;
	bool bUpdateCubemap = true;
	if (!bUsePerDayPhaseSkylightCubemaps)
	{
		UpdateSkyLight(Values, bUpdateCubemap);
		return;
	}
	UTextureCube* PrevCubemap = Prev.Cubemap;
	UTextureCube* NextCubemap = Next.Cubemap;
	Values.Cubemap = PrevCubemap;
	Values.DestinationCubemap = NextCubemap;
	if (PrevCubemap && NextCubemap)
	{
		if (Alpha == 1.0f)
		{
			Values.Cubemap = NextCubemap;
		}
		else if (Alpha != 0.0f && SkyLightComp && PrevCubemap != NextCubemap)
		{
			UTextureCube* Source = PrevCubemap;
			UTextureCube* Destination = NextCubemap;
			if (DirectOverrides.bOverrideTODMSkylightCubemap)
			{
				Source = OverrideCubemap;
				Destination = OverrideCubemap;
			}
			SkyLightComp->SetCubemapBlend(Source, Destination, Alpha);
			bUpdateCubemap = false;
		}
	}
	else
	{
		UE_LOG(LogFortDayNight, Warning, TEXT("UpdateSkyLightForTimeOfDay: bUsePerDayPhaseSkylightCubemaps is set, but no Cubemap is specified in the sky light values.  Either uncheck the flag or specify a cubemap.  ToDM: (%s)!"), *GetName());
		if (PrevCubemap != NextCubemap)
		{
			UE_LOG(LogFortDayNight, Error, TEXT("UpdateSkyLightForTimeOfDay: Previous Cubemap is %s, but Next Cubemap is %s.  It shouldn't be possible for one to be null without the other also being null.  ToDM: (%s)!"), PrevCubemap ? *PrevCubemap->GetName() : TEXT("None"), NextCubemap ? *NextCubemap->GetName() : TEXT("None"), *GetName());
		}
	}
	UpdateSkyLight(Values, bUpdateCubemap);
}

void AFortTimeOfDayManager::UpdateGlobalMaterialParameters()
{
	if (IsLightingSkippedForServer(this) || GetNetMode() == NM_DedicatedServer || !IsVisible())
	{
		return;
	}
	if (!GetWorld() || !MaterialParameterCollectionInstance)
	{
		return;
	}
	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		if (AFortPlayerController* FortPlayerController = Cast<AFortPlayerController>(PlayerController))
		{
			if (!FortPlayerController->MaterialParameterCollection)
			{
				FortPlayerController->UpdatePlayerMaterialParameters(MaterialParameterCollectionInstance);
			}
		}
	}
	static const FName FortniteActiveTimeOfDay(TEXT("FortniteActiveTimeOfDay"));
	static const FName RealGameTime(TEXT("RealGameTime"));
	static const FName TimeOfDay01(TEXT("TimeOfDay_0-1"));
	static const FName SunLightColor(TEXT("SunLightColor"));
	static const FName FogColor(TEXT("FogColor"));
	static const FName FogDirectionalInscatteringColor(TEXT("FogDirectionalInscatteringColor"));
	static const FName SunlightYTransformVector(TEXT("SunlightYTransformVector"));
	static const FName SunlightZTransformVector(TEXT("SunlightZTransformVector"));
	MaterialParameterCollectionInstance->SetVectorParameterValue(FortniteActiveTimeOfDay, FLinearColor(GetDayPhaseBlendWeight(EFortDayPhase::Morning), GetDayPhaseBlendWeight(EFortDayPhase::Day), GetDayPhaseBlendWeight(EFortDayPhase::Evening), GetDayPhaseBlendWeight(EFortDayPhase::Night)));
	MaterialParameterCollectionInstance->SetScalarParameterValue(RealGameTime, GetWorld()->GetRealTimeSeconds());
	MaterialParameterCollectionInstance->SetScalarParameterValue(TimeOfDay01, FMath::Clamp(TimeOfDay * 0.041666668f, 0.0f, 1.0f));
	MaterialParameterCollectionInstance->SetVectorParameterValue(SunLightColor, CurrentTimeOfDayDirectionalLightColor);
	MaterialParameterCollectionInstance->SetVectorParameterValue(FogColor, CurrentTimeOfDayFogValues.FogInscatteringColor);
	MaterialParameterCollectionInstance->SetVectorParameterValue(FogDirectionalInscatteringColor, CurrentTimeOfDayFogValues.DirectionalInscatteringColor);
	MaterialParameterCollectionInstance->SetVectorParameterValue(SunlightYTransformVector, UKismetMathLibrary::Conv_VectorToLinearColor(DirectionalLightQuat.GetAxisY()));
	MaterialParameterCollectionInstance->SetVectorParameterValue(SunlightZTransformVector, UKismetMathLibrary::Conv_VectorToLinearColor(DirectionalLightQuat.GetAxisZ()));
}

void AFortTimeOfDayManager::UpdateSkyMaterials()
{
	if (IsLightingSkippedForServer(this) || GetNetMode() == NM_DedicatedServer || !IsVisible())
	{
		return;
	}
	if (!SunOrMoonMeshComp)
	{
		return;
	}
	const bool bNight = CurrentDayNightPhase == EFortDayPhase::Night;
	SunOrMoonMeshComp->SetStaticMesh(bNight ? MoonMesh : SunMesh);
	const TArray<TObjectPtr<UMaterialInterface>>& Overrides = bNight ? MoonMaterialOverrides : SunMaterialOverrides;
	const int32 NumMaterials = SunOrMoonMeshComp->GetNumMaterials();
	for (int32 Index = 0; Index < FMath::Max(Overrides.Num(), NumMaterials); ++Index)
	{
		SunOrMoonMeshComp->SetMaterial(Index, Index < Overrides.Num() ? Overrides[Index].Get() : nullptr);
	}
	const double Scale = bNight ? MoonScale : SunScale;
	SunOrMoonMeshComp->SetRelativeScale3D(FVector(Scale));
}

void AFortTimeOfDayManager::UpdateLighting(float DeltaSeconds)
{
	if (IsLightingSkippedForServer(this) || GetNetMode() == NM_DedicatedServer || !IsVisible())
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
#if WITH_EDITORONLY_DATA
	if (!World->IsGameWorld())
	{
		if (!bUseSpecificTimeOfDayEditing)
		{
			UpdateLightingForEditor();
			return;
		}
		SetTimeOfDay(SpecificTimeOfDayEditing);
	}
#endif
	UpdateLightingForTimeOfDay(DeltaSeconds);
}

#if WITH_EDITOR
void AFortTimeOfDayManager::UpdateLightingForEditor()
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
}
#endif

void AFortTimeOfDayManager::UpdateLightingForTimeOfDay(float DeltaSeconds)
{
	if (IsLightingSkippedForServer(this) || GetNetMode() == NM_DedicatedServer || !IsVisible())
	{
		return;
	}
	CalculatePhaseBlend(TransitionFromPhase, TransitionToPhase, TransitionBlendPercent);
	PositionTheSunAndMoonModels(TimeOfDay);
	if (bBlendingInLightAndFogOverrides || bBlendingOutLightAndFogOverrides)
	{
		if (LightAndFogOverridesFadeTime > 0.0f)
		{
			const float Step = DeltaSeconds / LightAndFogOverridesFadeTime;
			CurrentLightAndFogBlendValue = FMath::Clamp(CurrentLightAndFogBlendValue, 0.0f, 1.0f);
			float BlendAlpha;
			if (bBlendingInLightAndFogOverrides)
			{
				BlendAlpha = CurrentLightAndFogBlendValue + Step;
				if (BlendAlpha >= 1.0f)
				{
					BlendAlpha = 1.0f;
					LightAndFogOverridesFadeTime = 0.0f;
				}
			}
			else
			{
				BlendAlpha = CurrentLightAndFogBlendValue - Step;
				if (BlendAlpha <= 0.0f)
				{
					const EFortDayPhase OutPhase = BlendingOutLightAndFogOverridesDayPhase;
					LightAndFogOverridesFadeTime = 0.0f;
					if (OutPhase != EFortDayPhase::NumPhases)
					{
						EndBlendLightAndFogPhaseSettingOverride();
						BlendingOutLightAndFogOverridesDayPhase = EFortDayPhase::NumPhases;
					}
					UpdateGlobalMaterialParameters();
					return;
				}
			}
			BlendLightAndFogPhaseSettingOverride(BlendAlpha);
		}
	}
	else
	{
		UpdateSkyMaterialsForTimeOfDay(TransitionFromPhase, TransitionToPhase, TransitionBlendPercent);
		if (TransitionFromPhase == TransitionToPhase)
		{
			const FDayPhaseInfo& Settings = GetLightAndFogPhaseSettings(TransitionFromPhase);
			UpdateHeightFog(Settings.ExpHeightFogValues);
			UpdateDirectionalLight(Settings.DirectionalLightValues, false, DeltaSeconds);
			UpdateSkyLight(Settings.SkyLightValues, true);
			UpdateThreatClouds(Settings.ThreatCloudValues);
			UpdateElementalCharValues(Settings.ElementalCharValues);
			UpdatePostProcessVolumesV2(static_cast<EFortTODMPostProcess::Type>(TransitionToPhase));
		}
		else
		{
			const FDayPhaseInfo& Prev = GetLightAndFogPhaseSettings(TransitionFromPhase);
			const FDayPhaseInfo& Next = GetLightAndFogPhaseSettings(TransitionToPhase);
			UpdateHeightFogForTimeOfDay(Prev.ExpHeightFogValues, Next.ExpHeightFogValues, TransitionBlendPercent);
			UpdateDirectionalLightForTimeOfDay(Prev.DirectionalLightValues, Next.DirectionalLightValues, TransitionBlendPercent, DeltaSeconds);
			UpdateSkyLightForTimeOfDay(Prev.SkyLightValues, Next.SkyLightValues, TransitionBlendPercent);
			UpdateThreatCloudsForTimeOfDay(Prev.ThreatCloudValues, Next.ThreatCloudValues, TransitionBlendPercent);
			FElementalCharValues ElementalValues;
			ElementalValues.FireCharColor = FMath::Lerp(Prev.ElementalCharValues.FireCharColor, Next.ElementalCharValues.FireCharColor, TransitionBlendPercent);
			ElementalValues.ElectricalCharEmissive = (Next.ElementalCharValues.ElectricalCharEmissive - Prev.ElementalCharValues.ElectricalCharEmissive) * TransitionBlendPercent + Prev.ElementalCharValues.ElectricalCharEmissive;
			UpdateElementalCharValues(ElementalValues);
			UpdatePostProcessVolumesV2(static_cast<EFortTODMPostProcess::Type>(TransitionToPhase));
			if (UPostProcessComponent* PostProcess = DayPhasePostProcessComponent[static_cast<uint8>(TransitionToPhase)])
			{
				PostProcess->BlendWeight = TransitionBlendPercent;
			}
		}
	}
	UpdateGlobalMaterialParameters();
}

void AFortTimeOfDayManager::UpdateSafeZoneMaterialParameters()
{
	if (IsLightingSkippedForServer(this) || GetNetMode() == NM_DedicatedServer || !IsVisible())
	{
		return;
	}
	if (!MaterialParameterCollection)
	{
		return;
	}
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(World->GetGameState());
	UFortGameStateComponent_BattleRoyaleGamePhaseLogic* PhaseLogic = UFortGameStateComponent_BattleRoyaleGamePhaseLogic::Get(World);
	if (!GameState || !PhaseLogic || !MaterialParameterCollectionInstance)
	{
		return;
	}
	FVector SafeZoneCenter = FVector::ZeroVector;
	IFortSafeZoneInterface* DefaultSafeZone = PhaseLogic;
	IFortSafeZoneInterface* ActiveSafeZone = nullptr;
	const uint8 DefaultState = static_cast<uint8>(DefaultSafeZone->GetSafeZoneState());
	bool bResolved = false;
	if (DefaultState == 2 || DefaultState == 3)
	{
		ActiveSafeZone = DefaultSafeZone;
		bResolved = DefaultState == 3;
	}
	if (!bResolved)
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (PlayerController && PlayerController->PlayerState && Pawn)
		{
			TArray<AActor*> Candidates;
			if (GameState->IsPlaygroundOrCreativePlaylist())
			{
				if (AFortVolume* IslandVolume = Cast<AFortPlayerStateAthena>(PlayerController->PlayerState)->GetCreativeIslandVolume())
				{
					for (AFortMissionStormShield* StormShield : IslandVolume->StormShields)
					{
						Candidates.Add(StormShield);
					}
				}
			}
			for (AFortMissionStormShield* StormShield : GameState->StormShields)
			{
				Candidates.Add(StormShield);
			}
			if (Candidates.Num() > 0)
			{
				bool bHandled = false;
				if (Candidates.Num() == 1 && Candidates[0])
				{
					AActor* Candidate = Candidates[0];
					if (!Candidate->HasAnyFlags(static_cast<EObjectFlags>(0x60000000)))
					{
						IFortSafeZoneInterface* CandidateSafeZone = Cast<IFortSafeZoneInterface>(Candidate);
						const uint8 CandidateState = static_cast<uint8>(CandidateSafeZone->GetSafeZoneState());
						if (CandidateState == 2 || CandidateState == 3)
						{
							ActiveSafeZone = CandidateSafeZone;
						}
						bHandled = true;
					}
				}
				if (!bHandled)
				{
					USceneComponent* PawnRoot = Pawn->GetRootComponent();
					const FVector PawnLocation = PawnRoot ? PawnRoot->GetComponentLocation() : FVector::ZeroVector;
					TArray<AActor*> Containing;
					for (AActor* Candidate : Candidates)
					{
						if (Candidate && !Candidate->HasAnyFlags(static_cast<EObjectFlags>(0x60000000)))
						{
							IFortSafeZoneInterface* CandidateSafeZone = Cast<IFortSafeZoneInterface>(Candidate);
							const uint8 CandidateState = static_cast<uint8>(CandidateSafeZone->GetSafeZoneState());
							if (CandidateState == 2 || CandidateState == 3)
							{
								const double Radius = CandidateSafeZone->GetSafeZoneRadius();
								const double RadiusSquared = Radius * Radius;
								const FVector CandidateCenter = CandidateSafeZone->GetSafeZoneCenter();
								const double DeltaX = PawnLocation.X - CandidateCenter.X;
								const double DeltaY = PawnLocation.Y - CandidateCenter.Y;
								if (DeltaX * DeltaX + DeltaY * DeltaY <= RadiusSquared)
								{
									Containing.Add(Candidate);
								}
							}
						}
					}
					if (Containing.Num() <= 0)
					{
						ActiveSafeZone = nullptr;
						SafeZoneCenter = PawnLocation;
					}
					else if (Containing.Num() == 1)
					{
						ActiveSafeZone = Containing[0] ? Cast<IFortSafeZoneInterface>(Containing[0]) : nullptr;
					}
					else
					{
						ActiveSafeZone = nullptr;
					}
				}
			}
		}
	}
	float SafeZoneRadius = 0.0f;
	if (ActiveSafeZone)
	{
		SafeZoneCenter = ActiveSafeZone->GetSafeZoneCenter();
		SafeZoneRadius = ActiveSafeZone->GetSafeZoneRadius();
	}
	static const FName AthenaSafeZoneCenter(TEXT("AthenaSafeZoneCenter"));
	static const FName AthenaSafeZoneRadius(TEXT("AthenaSafeZoneRadius"));
	static const FName AthenaSafeZoneGamePhaseStepTimeRemaining(TEXT("AthenaSafeZoneGamePhaseStepTimeRemaining"));
	MaterialParameterCollectionInstance->SetVectorParameterValue(AthenaSafeZoneCenter, UKismetMathLibrary::Conv_VectorToLinearColor(SafeZoneCenter));
	MaterialParameterCollectionInstance->SetScalarParameterValue(AthenaSafeZoneRadius, SafeZoneRadius);
	IFortSafeZoneInterface* TimeSource = ActiveSafeZone ? ActiveSafeZone : DefaultSafeZone;
	SafeZoneGamePhaseTimeRemaining = TimeSource->GetSafeZoneGamePhaseStepTimeRemaining();
	const int32 TotalSeconds = static_cast<int32>((SafeZoneGamePhaseTimeRemaining + SafeZoneGamePhaseTimeRemaining) - 0.5f) >> 1;
	const int32 Hours = TotalSeconds / 3600;
	const int32 Remainder = TotalSeconds % 3600;
	const int32 Minutes = Remainder / 60;
	const int32 Seconds = Remainder % 60;
	MaterialParameterCollectionInstance->SetVectorParameterValue(AthenaSafeZoneGamePhaseStepTimeRemaining, UKismetMathLibrary::Conv_VectorToLinearColor(FVector(static_cast<double>(Hours), static_cast<double>(Minutes), static_cast<double>(Seconds))));
}

static bool InhibitorSortPredicate(const FInhibitorData& A, const FInhibitorData& B)
{
	if (A.bIsVolumeInhibitor)
	{
		const double SizeA = A.VolumeScaledExtent.Size();
		const double SizeB = B.VolumeScaledExtent.Size();
		if (FMath::Abs(SizeA - SizeB) > 1e-8)
		{
			return SizeA > SizeB;
		}
	}

	return B.LastModifiedDate.GetTicks() > A.LastModifiedDate.GetTicks();
}

static bool FortTODHitCallbackSortPredicate(const FFortTimeOfDayHitCallback& A, const FFortTimeOfDayHitCallback& B)
{
	return (int32)A.Prio < (int32)B.Prio;
}

void AFortTimeOfDayManager::HandleDayPhaseChange()
{
	switch (CurrentDayNightPhase)
	{
	case EFortDayPhase::Morning:
		if (GetLocalRole() == ROLE_Authority)
		{
			if (AFortFeedbackManager* FeedbackManager = AFortFeedbackManager::GetFeedbackManager(this))
			{
				FFortFeedbackHandle FeedbackHandle;
				static const FName NAME_Daybreak(TEXT("Daybreak"));
				FeedbackHandle.EventName = NAME_Daybreak;
				FeedbackManager->TriggerFeedbackEvent(FeedbackHandle, nullptr, nullptr, -1.0f, true, true);
			}
		}
		break;
	case EFortDayPhase::Day:
	case EFortDayPhase::Evening:
		break;
	case EFortDayPhase::Night:
		if (GetLocalRole() == ROLE_Authority)
		{
			if (AFortFeedbackManager* FeedbackManager = AFortFeedbackManager::GetFeedbackManager(this))
			{
				FFortFeedbackHandle FeedbackHandle;
				static const FName NAME_Nightfall(TEXT("Nightfall"));
				FeedbackHandle.EventName = NAME_Nightfall;
				FeedbackManager->TriggerFeedbackEvent(FeedbackHandle, nullptr, nullptr, -1.0f, true, true);
			}
		}
		break;
	default:
		UE_LOG(LogFortDayNight, Warning, TEXT("Invalid EFortDayPhase in AFortTimeOfDayManager::HandleDayPhaseChange."));
		break;
	}

	if (CurrentDayNightPhase < EFortDayPhase::NumPhases)
	{
		AFortMissionManager* MissionManager = AFortMissionManager::GetFortMissionManager(GetWorld());
		if (MissionManager)
		{
			if (!DayPhaseChangeEventParams)
			{
				DayPhaseChangeEventParams = NewObject<UFortDayPhaseChangeParams>(this);
			}

			DayPhaseChangeEventParams->LightingAndFogManager = this;
			DayPhaseChangeEventParams->NewDayPhase = CurrentDayNightPhase;

			static const FName NAME_DayPhaseChange(TEXT("DayPhaseChange"));

			FFortMissionEvent MissionEvent{};
			MissionEvent.EventType = NAME_DayPhaseChange;
			MissionEvent.Params = DayPhaseChangeEventParams;

			AFortMissionManager::GetFortMissionManager(GetWorld())->ExecuteMissionEvent(MissionEvent);
			MissionManager->ExecuteMissionEvent(MissionEvent);
		}

		if (bBlendingOutLightAndFogOverrides)
		{
			if (BlendingOutLightAndFogOverridesDayPhase != CurrentDayNightPhase)
			{
				EndBlendLightAndFogPhaseSettingOverride(BlendingOutLightAndFogOverridesDayPhase);
				BlendingOutLightAndFogOverridesDayPhase = EFortDayPhase::NumPhases;
				bBlendingOutLightAndFogOverrides = false;

				if (LightAndFogPhaseSettingOverrides[(int32)CurrentDayNightPhase])
				{
					bBlendingInLightAndFogOverrides = true;
					LightAndFogOverridesFadeTime = FMath::Max(LightAndFogOverridesFadeTime, 0.0001f);
				}
				else
				{
					LightAndFogOverridesFadeTime = 0.0f;
				}
			}
		}
	}

	UpdateSkyMaterials();

	if (!IsTemplate())
	{
		OnDayPhaseChange();
	}

	OnDayPhaseChangeEvent.Broadcast(CurrentDayNightPhase, GetPreviousDayPhase(), false);

	if (bPerformOnDayPhaseChangeEventTimeSlicing)
	{
		if (DayPhaseChangeDelegates.Num() > 0)
		{
			if (DelegatesQueuedForProcessingDayPhaseChange.Num() > 0)
			{
				UE_LOG(LogFortDayNight, Warning, TEXT("AFortTimeOfDayManager::HandleDayPhaseChange: %d delegates queued from last day phase change have not been handled.  Forcing them all to be handled now."), DelegatesQueuedForProcessingDayPhaseChange.Num());
				ProcessQueuedDayPhaseChangeDelegates(true);
			}

			for (const TPair<FObjectKey, FDayNightPhaseChangeSignature>& DayPhaseChangeDelegate : DayPhaseChangeDelegates)
			{
				DelegatesQueuedForProcessingDayPhaseChange.Add(DayPhaseChangeDelegate.Value);
			}
		}
	}
}

void AFortTimeOfDayManager::ProcessQueuedDayPhaseChangeDelegates(bool bProcessAll)
{
	if (DelegatesQueuedForProcessingDayPhaseChange.Num() > 0)
	{
		const double StartTime = FPlatformTime::Seconds();
		const EFortDayPhase PreviousDayPhase = GetPreviousDayPhase();

		int32 NumProcessed = 0;
		for (FDayNightPhaseChangeSignature& QueuedDelegate : DelegatesQueuedForProcessingDayPhaseChange)
		{
			QueuedDelegate.Broadcast(CurrentDayNightPhase, PreviousDayPhase, false);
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

bool AFortTimeOfDayManager::AddDayPhaseChangedDelegate(const FDayNightPhaseChangeBlueprintEventSignature& Delegate, const bool bMakeInitialCall)
{
	if (!Delegate.IsBound())
	{
		UE_LOG(LogFortDayNight, Error, TEXT("AFortTimeOfDayManager::AddDayPhaseChangedDelegate: Delegate is not bound.  Cannot register for day phase change."));
		return false;
	}

	FDayNightPhaseChangeSignature NewDelegate;
	NewDelegate.AddUnique(Delegate);

	if (bPerformOnDayPhaseChangeEventTimeSlicing)
	{
		const FObjectKey ObjectKey(Delegate.GetUObject());
		if (DayPhaseChangeDelegates.Find(ObjectKey))
		{
			return false;
		}

		DayPhaseChangeDelegates.Add(ObjectKey, NewDelegate);
	}
	else
	{
		OnDayPhaseChangeEvent.AddUnique(Delegate);
	}

	if (bMakeInitialCall)
	{
		NewDelegate.Broadcast(CurrentDayNightPhase, GetPreviousDayPhase(), true);
	}

	return true;
}

bool AFortTimeOfDayManager::RemoveDayPhaseChangedDelegate(UObject* EventReceiver)
{
	if (bPerformOnDayPhaseChangeEventTimeSlicing)
	{
		DayPhaseChangeDelegates.Remove(FObjectKey(EventReceiver));
		return true;
	}

	OnDayPhaseChangeEvent.RemoveAll(EventReceiver);
	return true;
}

FGuid AFortTimeOfDayManager::RegisterPhaseHitCallback(FScriptDelegate Callback, EFortDayPhase DayPhase, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio)
{
	return RegisterTimeHitCallback(Callback, GetTimePhaseBegins(DayPhase), bRecurring, bBlockTriggeringThisCycle, Prio);
}

FGuid AFortTimeOfDayManager::RegisterTimeHitCallback(FScriptDelegate Callback, float InTimeOfDay, bool bRecurring, bool bBlockTriggeringThisCycle, EFortDayPhasePrio::Type Prio)
{
	const FGuid Handle = FGuid::NewGuid();

	FFortTimeOfDayHitCallback& NewCallback = TimeOfDayHitCallbacks.AddDefaulted_GetRef();
	NewCallback.Callback = Callback;
	NewCallback.TimeOfDay = InTimeOfDay;
	NewCallback.DayPhase = EFortDayPhase::Morning;
	NewCallback.bRecurring = bRecurring;
	NewCallback.bBlockTriggeringThisCycle = bBlockTriggeringThisCycle;
	NewCallback.Handle = Handle;
	NewCallback.Prio = Prio;

	TimeOfDayHitCallbacks.Sort(FortTODHitCallbackSortPredicate);

	return Handle;
}

void AFortTimeOfDayManager::SetTimeOfDayHitCallbacks(const TArray<FFortTimeOfDayHitCallback>& Callbacks)
{
	TimeOfDayHitCallbacks.Append(Callbacks);

	for (int32 CallbackIndex = 0; CallbackIndex < TimeOfDayHitCallbacks.Num(); ++CallbackIndex)
	{
		FFortTimeOfDayHitCallback& TimeOfDayHitCallback = TimeOfDayHitCallbacks[CallbackIndex];
		if (TimeOfDayHitCallback.TimeOfDay == -1.0f)
		{
			TimeOfDayHitCallback.TimeOfDay = GetTimePhaseBegins(TimeOfDayHitCallback.DayPhase);
		}
	}

	TimeOfDayHitCallbacks.Sort(FortTODHitCallbackSortPredicate);
}

bool AFortTimeOfDayManager::AddEnabledInhibitor(const FInhibitorData& InhibitorData, TArray<FInhibitorData>& Inhibitors)
{
	if (EnabledVolumeInhibitors.Num() <= 0 && EnabledGlobalInhibitors.Num() <= 0 && GetLocalRole() != ROLE_Authority)
	{
		if (AActor* OwnerActor = GetOwner())
		{
			if (UFortVolumeTimeOfDayComponent* VolumeTimeOfDayComponent = OwnerActor->FindComponentByClass<UFortVolumeTimeOfDayComponent>())
			{
				VolumeTimeOfDayComponent->ApplyTimeOfDayComponentSettings(true);
			}
		}
	}

	if (!InhibitorData.Inhibitor)
	{
		return false;
	}

	const bool bAlreadyEnabled = Inhibitors.ContainsByPredicate([&InhibitorData](const FInhibitorData& Existing)
	{
		return Existing.Inhibitor == InhibitorData.Inhibitor;
	});
	if (bAlreadyEnabled)
	{
		return false;
	}

	Inhibitors.Add(InhibitorData);
	Inhibitors.Sort(InhibitorSortPredicate);
	return true;
}

bool AFortTimeOfDayManager::RemoveEnabledInhibitor(const FInhibitorData& InhibitorData, TArray<FInhibitorData>& Inhibitors)
{
	if (!InhibitorData.Inhibitor)
	{
		return false;
	}

	const bool bContained = Inhibitors.ContainsByPredicate([&InhibitorData](const FInhibitorData& Existing)
	{
		return Existing.Inhibitor == InhibitorData.Inhibitor;
	});
	if (!bContained)
	{
		return false;
	}

	Inhibitors.RemoveAll([&InhibitorData](const FInhibitorData& Existing)
	{
		return Existing.Inhibitor == InhibitorData.Inhibitor;
	});

	Inhibitors.Sort(InhibitorSortPredicate);
	return true;
}

void AFortTimeOfDayManager::EnableLastInhibitor(const TArray<FInhibitorData>& Inhibitors)
{
	if (Inhibitors.Num() != 0)
	{
		TArray<FInhibitorData>& SortedInhibitors = const_cast<TArray<FInhibitorData>&>(Inhibitors);
		SortedInhibitors.Sort(InhibitorSortPredicate);

		const FInhibitorData& LastInhibitorData = SortedInhibitors.Last();
		if (AActor* NewLastInhibitor = LastInhibitorData.Inhibitor)
		{
			if (LastEnabledInhibitor)
			{
				NotifyInhibitorEnabled(LastEnabledInhibitor, false);
			}

			NotifyInhibitorEnabled(LastInhibitorData.Inhibitor, true);
			LastEnabledInhibitor = LastInhibitorData.Inhibitor;
		}
	}
}

void AFortTimeOfDayManager::EnableGlobalInhibitor(const FInhibitorData& InhibitorData)
{
	DisableVolumeInhibitor(InhibitorData);

	if (AddEnabledInhibitor(InhibitorData, EnabledGlobalInhibitors) && EnabledVolumeInhibitors.Num() == 0)
	{
		EnableLastInhibitor(EnabledGlobalInhibitors);
	}
}

void AFortTimeOfDayManager::EnableVolumeInhibitor(const FInhibitorData& InhibitorData)
{
	DisableGlobalInhibitor(InhibitorData);

	if (AddEnabledInhibitor(InhibitorData, EnabledVolumeInhibitors))
	{
		EnableLastInhibitor(EnabledVolumeInhibitors);
	}
}

void AFortTimeOfDayManager::DisableGlobalInhibitor(const FInhibitorData& InhibitorData)
{
	if (RemoveEnabledInhibitor(InhibitorData, EnabledGlobalInhibitors) && EnabledVolumeInhibitors.Num() == 0)
	{
		if (EnabledGlobalInhibitors.Num() > 0)
		{
			UE_LOG(LogFortDayNight, Verbose, TEXT("AFortTimeOfDayManager::DisableGlobalInhibitor Called EnableLastGlobalInhibitor"));
			EnableLastInhibitor(EnabledGlobalInhibitors);
		}
		else
		{
			UE_LOG(LogFortDayNight, Verbose, TEXT("AFortTimeOfDayManager::DisableGlobalInhibitor Called SetDefaultSettings"));
			Inhibitor_SetDefaultSettings();
		}
	}
}

void AFortTimeOfDayManager::DisableVolumeInhibitor(const FInhibitorData& InhibitorData)
{
	if (RemoveEnabledInhibitor(InhibitorData, EnabledVolumeInhibitors))
	{
		if (LastEnabledInhibitor)
		{
			NotifyInhibitorEnabled(LastEnabledInhibitor, true);
		}

		if (EnabledVolumeInhibitors.Num() > 0)
		{
			UE_LOG(LogFortDayNight, Verbose, TEXT("AFortTimeOfDayManager::OnClientDisableVolumeInhibitor called EnableLastVolumeInhibitor"));
			EnableLastInhibitor(EnabledVolumeInhibitors);
		}
		else if (EnabledGlobalInhibitors.Num() > 0)
		{
			UE_LOG(LogFortDayNight, Verbose, TEXT("AFortTimeOfDayManager::OnClientDisableVolumeInhibitor called EnableLastGlobalInhibitor"));
			EnableLastInhibitor(EnabledGlobalInhibitors);
		}
		else
		{
			UE_LOG(LogFortDayNight, Verbose, TEXT("AFortTimeOfDayManager::OnClientDisableVolumeInhibitor called SetDefaultSettings"));
			Inhibitor_SetDefaultSettings();
		}
	}
}

void AFortTimeOfDayManager::UpdateInhibitorLastModificationDate(const FInhibitorData& InhibitorData)
{
	bool bModifiedVolumeInhibitor = false;

	for (FInhibitorData& EnabledInhibitor : EnabledVolumeInhibitors)
	{
		if (EnabledInhibitor.Inhibitor == InhibitorData.Inhibitor)
		{
			EnabledInhibitor = InhibitorData;
			bModifiedVolumeInhibitor = true;
			break;
		}
	}

	bool bModifiedGlobalInhibitor = false;

	for (FInhibitorData& EnabledInhibitor : EnabledGlobalInhibitors)
	{
		if (EnabledInhibitor.Inhibitor == InhibitorData.Inhibitor)
		{
			EnabledInhibitor = InhibitorData;
			bModifiedGlobalInhibitor = true;
			break;
		}
	}

	if (bModifiedVolumeInhibitor || bModifiedGlobalInhibitor)
	{
		EnabledVolumeInhibitors.Sort(InhibitorSortPredicate);
		EnabledGlobalInhibitors.Sort(InhibitorSortPredicate);

		if (EnabledVolumeInhibitors.Num() > 0)
		{
			EnableLastInhibitor(EnabledVolumeInhibitors);
		}
		else if (EnabledGlobalInhibitors.Num() > 0)
		{
			EnableLastInhibitor(EnabledGlobalInhibitors);
		}
	}
}

void AFortTimeOfDayManager::Inhibitor_SetDefaultSettings()
{
	if (!(IsRunningDedicatedServer() && (NetDriverName == NAME_None || NetDriverName == NAME_GameNetDriver)) && GetNetMode() != NM_DedicatedServer)
	{
		DirectionalLightComponent->SetLightColor(FLinearColor::White, true);
		DirectionalLightComponent->SetIntensity(2.74f);
		SetHeightFogEnabled(true);

		if (DefaultSkydomeMaterial)
		{
			GetSkyDomeMeshComponent()->SetMaterial(0, DefaultSkydomeMaterial);
		}

		OnRep_DirectOverrides();
	}

	if (LastEnabledInhibitor)
	{
		NotifyInhibitorEnabled(LastEnabledInhibitor, false);
		LastEnabledInhibitor = nullptr;
	}

	if (AActor* OwnerActor = GetOwner())
	{
		if (UFortVolumeTimeOfDayComponent* VolumeTimeOfDayComponent = OwnerActor->FindComponentByClass<UFortVolumeTimeOfDayComponent>())
		{
			VolumeTimeOfDayComponent->ApplyTimeOfDayComponentSettings(false);
		}
	}
}

void AFortTimeOfDayManager::TryToUpdateFogForInhibitors()
{
	if (GetLocalRole() != ROLE_Authority && (EnabledVolumeInhibitors.Num() > 0 || EnabledGlobalInhibitors.Num() > 0))
	{
		UpdateLighting(0.0f);
	}
}

void AFortTimeOfDayManager::ApplyInhibitorFogOverrides(float FogDensity, FLinearColor FogColor, float FogStartDistance)
{
	OverrideFogColor = FogColor;
	OverrideFogStartDistance = FogStartDistance;
	OverrideFogDensity = FogDensity;
	UpdateLighting(0.0f);
}

AActor* AFortTimeOfDayManager::GetLastEnabledInhibitor() const
{
	return LastEnabledInhibitor;
}

bool AFortTimeOfDayManager::HasInhibitors() const
{
	return EnabledVolumeInhibitors.Num() > 0 || EnabledGlobalInhibitors.Num() > 0;
}

FLinearColor AFortTimeOfDayManager::GetDirectOverrideFogColor() const
{
	if ((IsRunningDedicatedServer() && (NetDriverName == NAME_None || NetDriverName == NAME_GameNetDriver)) || GetNetMode() == NM_DedicatedServer)
	{
		return DirectOverrides.OverriddenFogColor;
	}

	return OverrideFogColor;
}

float AFortTimeOfDayManager::GetDirectOverrideFogDensity() const
{
	if ((IsRunningDedicatedServer() && (NetDriverName == NAME_None || NetDriverName == NAME_GameNetDriver)) || GetNetMode() == NM_DedicatedServer)
	{
		return DirectOverrides.OverriddenFogDensity;
	}

	return OverrideFogDensity;
}

float AFortTimeOfDayManager::GetDirectOverrideFogStartDistance() const
{
	if ((IsRunningDedicatedServer() && (NetDriverName == NAME_None || NetDriverName == NAME_GameNetDriver)) || GetNetMode() == NM_DedicatedServer)
	{
		return DirectOverrides.OverriddenFogStartDistance;
	}

	return OverrideFogStartDistance;
}

void AFortTimeOfDayManager::NotifyInhibitorEnabled(AActor* Inhibitor, bool bEnabled)
{
	ITimeOfDayInhibitor::Execute_OnDominantChanged(Inhibitor, bEnabled);
}

void AFortTimeOfDayManager::AddLightAndFogPhaseSettingOverride(EFortDayPhase DayPhase, TSubclassOf<UFortDayPhaseInfoOverride> DayPhaseInfoOverride, float BlendInLength)
{
	EndBlendLightAndFogPhaseSettingOverride(DayPhase);

	if (DayPhaseInfoOverride)
	{
		UFortDayPhaseInfoOverride* NewOverride = NewObject<UFortDayPhaseInfoOverride>(this, DayPhaseInfoOverride);
		LightAndFogPhaseSettingOverrides[(int32)DayPhase] = NewOverride;

		if (NewOverride)
		{
			NewOverride->DayPhaseInfo.LowPriPostProcessComponent = LightAndFogPhaseSettings[(int32)DayPhase].LowPriPostProcessComponent;

			UpdatePhaseLengths();

			if (CurrentDayNightPhase == DayPhase)
			{
				bBlendingInLightAndFogOverrides = true;
				bBlendingOutLightAndFogOverrides = false;

				if (BlendInLength > 0.0f || BlendInLength == -1.0f)
				{
					LightAndFogOverridesFadeTime = BlendInLength;
					BlendLightAndFogPhaseSettingOverride(CurrentLightAndFogBlendValue);
				}
				else
				{
					BlendLightAndFogPhaseSettingOverride(1.0f);
					LightAndFogOverridesFadeTime = 0.0f;
				}
			}
		}
	}
}

void AFortTimeOfDayManager::AddLightAndFogPhaseSettingOverrideMulticast_Implementation(EFortDayPhase DayPhase, TSubclassOf<UFortDayPhaseInfoOverride> DayPhaseInfoOverride, float BlendInLength)
{
	AddLightAndFogPhaseSettingOverride(DayPhase, DayPhaseInfoOverride, BlendInLength);
}

void AFortTimeOfDayManager::RemoveLightAndFogPhaseSettingOverride(EFortDayPhase DayPhase, float BlendOutLength)
{
	if (CurrentDayNightPhase != DayPhase || !LightAndFogPhaseSettingOverrides[(int32)DayPhase])
	{
		EndBlendLightAndFogPhaseSettingOverride(DayPhase);
		return;
	}

	if (bBlendingOutLightAndFogOverrides)
	{
		if (BlendingOutLightAndFogOverridesDayPhase != EFortDayPhase::NumPhases && BlendingOutLightAndFogOverridesDayPhase != DayPhase)
		{
			EndBlendLightAndFogPhaseSettingOverride(BlendingOutLightAndFogOverridesDayPhase);
			BlendingOutLightAndFogOverridesDayPhase = EFortDayPhase::NumPhases;
		}
	}

	bBlendingInLightAndFogOverrides = false;
	bBlendingOutLightAndFogOverrides = true;

	if (BlendOutLength > 0.0f || BlendOutLength == -1.0f)
	{
		BlendingOutLightAndFogOverridesDayPhase = DayPhase;
		LightAndFogOverridesFadeTime = BlendOutLength;
	}
	else
	{
		EndBlendLightAndFogPhaseSettingOverride(DayPhase);
		bBlendingOutLightAndFogOverrides = false;
		LightAndFogOverridesFadeTime = 0.0f;
	}
}

void AFortTimeOfDayManager::RemoveLightAndFogPhaseSettingOverrideMulticast_Implementation(EFortDayPhase DayPhase, float BlendOutLength)
{
	RemoveLightAndFogPhaseSettingOverride(DayPhase, BlendOutLength);
}

void AFortTimeOfDayManager::EndBlendLightAndFogPhaseSettingOverride(EFortDayPhase DayPhase)
{
	if ((uint8)DayPhase < (uint8)EFortDayPhase::NumPhases)
	{
		if (UFortDayPhaseInfoOverride* Override = LightAndFogPhaseSettingOverrides[(int32)DayPhase])
		{
			Override->MarkAsGarbage();
			LightAndFogPhaseSettingOverrides[(int32)DayPhase] = nullptr;
		}
	}
	else
	{
		ensureMsgf(DayPhase >= EFortDayPhase::Morning && DayPhase < EFortDayPhase::NumPhases, TEXT("DayPhase >= EFortDayPhase::Morning && DayPhase < EFortDayPhase::NumPhases"));
	}
}

void AFortTimeOfDayManager::EndBlendLightAndFogPhaseSettingOverride()
{
	if (bBlendingOutLightAndFogOverrides)
	{
		EndBlendLightAndFogPhaseSettingOverride(BlendingOutLightAndFogOverridesDayPhase);
		bBlendingInLightAndFogOverrides = false;
		bBlendingOutLightAndFogOverrides = false;
		CurrentLightAndFogBlendValue = 0.0f;
	}
	else
	{
		bBlendingInLightAndFogOverrides = false;
		bBlendingOutLightAndFogOverrides = false;
	}
}

void AFortTimeOfDayManager::BlendLightAndFogPhaseSettingOverride(float Alpha)
{
	if (bBlendingInLightAndFogOverrides || bBlendingOutLightAndFogOverrides)
	{
		const EFortDayPhase DayPhase = CurrentDayNightPhase;
		CurrentLightAndFogBlendValue = FMath::Clamp(Alpha, 0.0f, 1.0f);

		const FDayPhaseInfo& OverrideSettings = GetLightAndFogPhaseSettings(DayPhase);
		UpdateSkyMaterialsForTimeOfDay(CurrentDayNightPhase, CurrentDayNightPhase, Alpha);
		UpdateHeightFogForTimeOfDay(LightAndFogPhaseSettings[(int32)DayPhase].ExpHeightFogValues, OverrideSettings.ExpHeightFogValues, Alpha);

		const FDayPhaseInfo& BlendTarget = bBlendingInLightAndFogOverrides ? OverrideSettings : LightAndFogPhaseSettings[(int32)DayPhase];

		UpdateDirectionalLight(BlendTarget.DirectionalLightValues, false, (float)(1.0 / 30.0));
		UpdateSkyLight(BlendTarget.SkyLightValues, true);
		UpdateThreatClouds(BlendTarget.ThreatCloudValues);
		UpdateElementalCharValues(BlendTarget.ElementalCharValues);
		UpdatePostProcessVolumesV2((EFortTODMPostProcess::Type)CurrentDayNightPhase);
	}
}

void AFortTimeOfDayManager::UpdateSkyMaterialsForTimeOfDay(EFortDayPhase FromPhase, EFortDayPhase ToPhase, float Alpha)
{
	if ((IsRunningDedicatedServer() && (NetDriverName == NAME_None || NetDriverName == NAME_GameNetDriver)) || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (!IsVisible() || !ActiveSkyBoxMat)
	{
		return;
	}

	FDayPhaseInfo FromInfo = GetLightAndFogPhaseSettings(FromPhase);
	FDayPhaseInfo ToInfo = GetLightAndFogPhaseSettings(ToPhase);

	if (bBlendingInLightAndFogOverrides || bBlendingOutLightAndFogOverrides)
	{
		FromInfo = LightAndFogPhaseSettings[(int32)FromPhase];
		ToInfo = GetLightAndFogPhaseSettings(ToPhase);
	}

	ActiveSkyBoxMat->K2_InterpolateMaterialInstanceParams(FromInfo.SkyMaterialInstance, ToInfo.SkyMaterialInstance, Alpha);

	if (WeatherComponent)
	{
		WeatherComponent->ModifySkyMaterial(ActiveSkyBoxMat);
	}

	StarMapMID->K2_InterpolateMaterialInstanceParams(FromInfo.StarMapMaterialInstance, ToInfo.StarMapMaterialInstance, Alpha);

	if (bUseStormValues && StormStrength > 0.0f && StormMaterialInst)
	{
		ActiveSkyBoxMat->K2_InterpolateMaterialInstanceParams(ActiveSkyBoxMat, StormMaterialInst, StormStrength);
	}

	if (MaterialParameterCollectionInstance)
	{
		FLinearColor CloudsDirectSunLightColor = FLinearColor::White;
		static const FName NAME_CloudsDirectSunLightColorParameter(TEXT("Clouds - Direct Sun Light Color"));
		ActiveSkyBoxMat->GetVectorParameterValue(FHashedMaterialParameterInfo(NAME_CloudsDirectSunLightColorParameter), CloudsDirectSunLightColor, false);
		static const FName NAME_CloudsDirectSunLightColor(TEXT("CloudsDirectSunLightColor"));
		MaterialParameterCollectionInstance->SetVectorParameterValue(NAME_CloudsDirectSunLightColor, CloudsDirectSunLightColor);

		FLinearColor CloudsZenithColor = FLinearColor::White;
		static const FName NAME_CloudsZenithColorParameter(TEXT("Clouds - Zenith Color"));
		ActiveSkyBoxMat->GetVectorParameterValue(FHashedMaterialParameterInfo(NAME_CloudsZenithColorParameter), CloudsZenithColor, false);
		static const FName NAME_CloudsZenithColor(TEXT("CloudsZenithColor"));
		MaterialParameterCollectionInstance->SetVectorParameterValue(NAME_CloudsZenithColor, CloudsZenithColor);
	}
}

void AFortTimeOfDayManager::SetupPostProcessMaterial(UMaterialInterface* NewPostProcessMaterial)
{
	if (IFortTimeOfDayManagerInterface::IsPlayerOutlinesMaterialEnabled())
	{
		UMaterialInstanceDynamic* OldPostProcessMaterialMID = PostProcessMaterialMID;

		if (!NewPostProcessMaterial)
		{
			NewPostProcessMaterial = BasePostProcessMaterial;
		}

		UMaterialInstanceDynamic* NewMID = nullptr;
		if (NewPostProcessMaterial)
		{
			NewMID = UMaterialInstanceDynamic::Create(NewPostProcessMaterial, this, NAME_None);
		}

		PostProcessMaterialMID = NewMID;

		for (uint8 PhaseIndex = 0; PhaseIndex < 4; ++PhaseIndex)
		{
			UPostProcessComponent* PostProcessComponent = DayPhasePostProcessComponent[PhaseIndex];
			if (!PostProcessComponent)
			{
				continue;
			}

			bool bChanged = false;
			if (OldPostProcessMaterialMID)
			{
				PostProcessComponent->Settings.RemoveBlendable(TScriptInterface<IBlendableInterface>(OldPostProcessMaterialMID));
				bChanged = true;
			}

			if (PostProcessMaterialMID && bPostProcessMaterialEnabled)
			{
				PostProcessComponent->Settings.AddBlendable(TScriptInterface<IBlendableInterface>(PostProcessMaterialMID), 1.0f);
				bChanged = true;
			}

			if (bChanged)
			{
				UpdateLowPriPostProcessComponent((EFortDayPhase)PhaseIndex);
			}
		}
	}
}

void AFortTimeOfDayManager::UpdateLowPriPostProcessComponent(EFortDayPhase DayPhase)
{
	if (DayPhase != EFortDayPhase::Morning)
	{
		if (GetWorld())
		{
			UPostProcessComponent* PostProcessComponent = DayPhasePostProcessComponent[(int32)DayPhase];
			const FDayPhaseInfo& PhaseSettings = GetLightAndFogPhaseSettings(DayPhase);
			UPostProcessComponent* LowPriPostProcessComponent = PhaseSettings.LowPriPostProcessComponent;

			if (LowPriPostProcessComponent && PostProcessComponent)
			{
				if (PostProcessComponent->Priority - 4.0f != LowPriPostProcessComponent->Priority)
				{
					UE_LOG(LogFortDayNight, Warning, TEXT("Phase %s has Low Priority Post Process Volume with the wrong priority set!  Post-Processing will not apply in the correct order!"), *IFortTimeOfDayManagerInterface::GetNameOfPhase(DayPhase));
				}

				LowPriPostProcessComponent->Settings = PostProcessComponent->Settings;
				LowPriPostProcessComponent->BlendWeight = 1.0f;
			}
		}
	}
}

void AFortTimeOfDayManager::UpdatePostProcessVolumes(EFortDayPhase InCurrentTimeOfDayEditing)
{
	UpdatePostProcessVolumesV2((EFortTODMPostProcess::Type)InCurrentTimeOfDayEditing);
}

void AFortTimeOfDayManager::UpdatePostProcessVolumesV2(EFortTODMPostProcess::Type InCurrentTimeOfDayEditing)
{
	bool bActorsNotInitialized = false;
	if (GetWorld() && !GetWorld()->AreActorsInitialized())
	{
		bActorsNotInitialized = true;
	}

	for (uint8 PhaseIndex = 0; PhaseIndex < 4; ++PhaseIndex)
	{
		if (UPostProcessComponent* PostProcessComponent = DayPhasePostProcessComponent[PhaseIndex])
		{
			PostProcessComponent->BlendWeight = PhaseIndex > (uint8)InCurrentTimeOfDayEditing ? 0.0f : 1.0f;

			if (!bHasClonedPPVs || (bActorsNotInitialized && EnabledVolumeInhibitors.Num() <= 0 && EnabledGlobalInhibitors.Num() <= 0))
			{
				UpdateLowPriPostProcessComponent((EFortDayPhase)PhaseIndex);
			}
		}
	}

	bHasClonedPPVs = 1;
}

void AFortTimeOfDayManager::SetPostProcessMaterialEnabled(bool bEnabled)
{
	if (IFortTimeOfDayManagerInterface::IsPlayerOutlinesMaterialEnabled())
	{
		bPostProcessMaterialEnabled = bEnabled;

		if (PostProcessMaterialMID)
		{
			for (uint8 PhaseIndex = 0; PhaseIndex < 4; ++PhaseIndex)
			{
				if (UPostProcessComponent* PostProcessComponent = DayPhasePostProcessComponent[PhaseIndex])
				{
					if (!bPostProcessMaterialEnabled)
					{
						PostProcessComponent->Settings.RemoveBlendable(TScriptInterface<IBlendableInterface>(PostProcessMaterialMID));
					}
					else
					{
						PostProcessComponent->Settings.AddBlendable(TScriptInterface<IBlendableInterface>(PostProcessMaterialMID), 1.0f);
					}

					UpdateLowPriPostProcessComponent((EFortDayPhase)PhaseIndex);
				}
			}
		}
	}
}

bool AFortTimeOfDayManager::OverridePostProcessMaterial(UMaterialInterface* NewPostProcessMaterial)
{
	if (!NewPostProcessMaterial)
	{
		return false;
	}

	if (PostProcessMaterialMID && PostProcessMaterialMID->IsChildOf(NewPostProcessMaterial))
	{
		return false;
	}

	SetupPostProcessMaterial(NewPostProcessMaterial);
	return true;
}

UMaterialInstanceDynamic* AFortTimeOfDayManager::GetPostProcessMaterial() const
{
	return PostProcessMaterialMID;
}

bool AFortTimeOfDayManager::IsPostProcessMaterialEnabled() const
{
	return bPostProcessMaterialEnabled;
}

void AFortTimeOfDayManager::SpawnOverridePostProcessActor()
{
	UPostProcessComponent* TemplatePostProcessComponent = nullptr;

	if (UClass* PostProcessActorClass = DirectOverrides.OverriddenPostProcessActorClass)
	{
		TArray<UObject*> ClassSubobjects;
		GetObjectsWithOuter(PostProcessActorClass, ClassSubobjects, true, RF_NoFlags, EInternalObjectFlags::None);

		for (UObject* ClassSubobject : ClassSubobjects)
		{
			if (ClassSubobject && ClassSubobject->GetClass()->IsChildOf(UPostProcessComponent::StaticClass()))
			{
				TemplatePostProcessComponent = static_cast<UPostProcessComponent*>(ClassSubobject);
				break;
			}
		}

		if (!TemplatePostProcessComponent)
		{
			UE_LOG(LogFortDayNight, Warning, TEXT("AFortTimeOfDayManager::OnRep_DirectOverrides(): We were given a post-process actor class that didn't have a post-process component in it!  No post-process will be used."));
		}
	}

	if (TemplatePostProcessComponent)
	{
		if (!OverridePostProcessComponent)
		{
			OverridePostProcessComponent = NewObject<UPostProcessComponent>(this);
			AddOwnedComponent(OverridePostProcessComponent);
			OverridePostProcessComponent->SetupAttachment(RootComponent);
			OverridePostProcessComponent->RegisterComponent();
			OverridePostProcessComponent->Priority = -1.0f;
			OverridePostProcessComponent->bUnbound = true;
			OverridePostProcessComponent->BlendWeight = 1.0f;
		}

		OverridePostProcessComponent->Settings = TemplatePostProcessComponent->Settings;
	}
	else if (OverridePostProcessComponent)
	{
		OverridePostProcessComponent->SetVisibility(false, true);
		OverridePostProcessComponent->bEnabled = false;
		OverridePostProcessComponent->DestroyComponent(false);
		OverridePostProcessComponent = nullptr;
	}

	SetPostProcessVolumesEnabled(IsVisible());
}

void AFortTimeOfDayManager::SetPostProcessVolumesEnabled(bool bEnabled)
{
	const bool bEnableDayPhaseVolumes = bEnabled && OverridePostProcessComponent == nullptr;

	for (uint8 PhaseIndex = 0; PhaseIndex < 4; ++PhaseIndex)
	{
		if (UPostProcessComponent* PostProcessComponent = DayPhasePostProcessComponent[PhaseIndex])
		{
			PostProcessComponent->SetVisibility(bEnableDayPhaseVolumes, true);
			PostProcessComponent->bEnabled = bEnableDayPhaseVolumes;
		}

		const FDayPhaseInfo& PhaseSettings = GetLightAndFogPhaseSettings((EFortDayPhase)PhaseIndex);
		if (UPostProcessComponent* LowPriPostProcessComponent = PhaseSettings.LowPriPostProcessComponent)
		{
			LowPriPostProcessComponent->SetVisibility(bEnableDayPhaseVolumes, true);
			LowPriPostProcessComponent->bEnabled = bEnableDayPhaseVolumes;
		}
	}

	if (OverridePostProcessComponent)
	{
		OverridePostProcessComponent->SetVisibility(bEnabled, true);
		OverridePostProcessComponent->bEnabled = bEnabled;
	}
}

void AFortTimeOfDayManager::SetupComponents()
{
	if (GetLocalRole() == ROLE_Authority && !WeatherComponent)
	{
		WeatherComponent = FindComponentByClass<UFortTimeOfDayWeatherComponent>();
#if WITH_EDITORONLY_DATA
		OriginalWeatherComponent = WeatherComponent;
#endif
	}

	UpdateSkyMaterials();

	if (SkyDomeMeshComp)
	{
		if (!SkyDomeMaterial)
		{
			SkyDomeMaterial = SkyDomeMeshComp->GetMaterial(0);
		}

		ActiveSkyBoxMat = SkyDomeMeshComp->CreateDynamicMaterialInstance(0, SkyDomeMaterial, NAME_None);

		if (!DefaultSkydomeMaterial)
		{
			DefaultSkydomeMaterial = ActiveSkyBoxMat;
		}

		if (CloudMaskTexture)
		{
			static const FName NAME_CloudMask(TEXT("Cloud Mask"));
			ActiveSkyBoxMat->SetTextureParameterValue(NAME_CloudMask, CloudMaskTexture);
		}
	}

	if (StarMapMeshComp)
	{
		if (!StarMapMaterial)
		{
			StarMapMaterial = StarMapMeshComp->GetMaterial(0);
		}

		StarMapMID = StarMapMeshComp->CreateDynamicMaterialInstance(0, StarMapMaterial, NAME_None);
	}

	if (UWorld* World = GetWorld())
	{
		if (!World->IsGameWorld())
		{
			if (MaterialParameterCollection)
			{
				MaterialParameterCollectionInstance = World->GetParameterCollectionInstance(MaterialParameterCollection);
			}

			UpdateLighting(0.0f);
		}
	}
}

void AFortTimeOfDayManager::OnRep_WeatherComponent()
{
	if (WeatherComponent)
	{
		OnWeatherComponentSet.Broadcast(WeatherComponent);
	}
}

UFortTimeOfDayWeatherComponent* AFortTimeOfDayManager::GetWeatherComponent() const
{
	return WeatherComponent;
}

void AFortTimeOfDayManager::RegisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature)
{
	OnWeatherComponentSet.Add(DelegateSignature);
}

void AFortTimeOfDayManager::UnregisterForWeatherComponentSetEvent(FOnWeatherComponentSetBlueprintEventSignature DelegateSignature)
{
	OnWeatherComponentSet.Remove(DelegateSignature);
}

UMaterialParameterCollection* AFortTimeOfDayManager::GetMaterialParameterCollection() const
{
	return MaterialParameterCollection;
}

UStaticMeshComponent* AFortTimeOfDayManager::GetSkyDomeMeshComponent() const
{
	return SkyDomeMeshComp;
}

bool AFortTimeOfDayManager::IsLocalTimeOfDayManager() const
{
	return bIsLocalTimeOfDayManager;
}

void AFortTimeOfDayManager::SetIsLocalTimeOfDayManager(bool bIsLocal)
{
	bIsLocalTimeOfDayManager = bIsLocal;
}

bool AFortTimeOfDayManager::IsSkipNightEnabled() const
{
	return bSkipNight;
}

void AFortTimeOfDayManager::SetSkipNight(bool bInSkipNight)
{
	bSkipNight = bInSkipNight;
}

TArray<FThreatLocationInfo> AFortTimeOfDayManager::GetThreatClouds() const
{
	if (AFortThreatVisualsManager* ThreatVisualsManager = AFortThreatVisualsManager::GetThreatVisualsManager(this))
	{
		return ThreatVisualsManager->GetThreatClouds();
	}

	return TArray<FThreatLocationInfo>();
}

#if WITH_EDITOR
FTimeOfDayEditorViewSettings AFortTimeOfDayManager::GetEditorViewSettings() const
{
	FTimeOfDayEditorViewSettings Settings;
	Settings.CurrentTimeOfDayEditing = CurrentTimeOfDayEditing;
	Settings.CurrentTimeOfDayEditingInHours = CurrentTimeOfDayEditingInHours;
	Settings.bUseSpecificTimeOfDayEditing = bUseSpecificTimeOfDayEditing;
	Settings.SpecificTimeOfDayEditingString = SpecificTimeOfDayEditingString;
	Settings.SpecificTimeOfDayEditing = SpecificTimeOfDayEditing;
	Settings.bPIEWithTimeFrozen = bPIEWithTimeFrozen;
	Settings.bUseOverrideLightAngle = bUseOverrideLightAngle;
	Settings.OverrideLightAngle = OverrideLightAngle;
	return Settings;
}

void AFortTimeOfDayManager::SetEditorViewSettings(const FTimeOfDayEditorViewSettings& InSettings)
{
	bool bTimeChanged = false;
	bool bChanged = false;

	if (InSettings.CurrentTimeOfDayEditingInHours != CurrentTimeOfDayEditingInHours)
	{
		CurrentTimeOfDayEditingInHours = InSettings.CurrentTimeOfDayEditingInHours;
		bChanged = true;
	}

	if (CurrentTimeOfDayEditing != InSettings.CurrentTimeOfDayEditing)
	{
		CurrentTimeOfDayEditing = InSettings.CurrentTimeOfDayEditing;
		bChanged = true;
	}

	if (bUseSpecificTimeOfDayEditing != InSettings.bUseSpecificTimeOfDayEditing)
	{
		bUseSpecificTimeOfDayEditing = InSettings.bUseSpecificTimeOfDayEditing;
		bChanged = true;
	}

	if (InSettings.SpecificTimeOfDayEditing != SpecificTimeOfDayEditing)
	{
		float NewSpecificTimeOfDayEditing = InSettings.SpecificTimeOfDayEditing;
		if (NewSpecificTimeOfDayEditing == 24.0f)
		{
			NewSpecificTimeOfDayEditing = 0.0f;
		}

		SpecificTimeOfDayEditing = NewSpecificTimeOfDayEditing;
		bTimeChanged = true;
		bChanged = true;
	}

	if (SpecificTimeOfDayEditingString != InSettings.SpecificTimeOfDayEditingString)
	{
		SpecificTimeOfDayEditingString = InSettings.SpecificTimeOfDayEditingString;
		bTimeChanged = true;
		bChanged = true;
	}

	if (bPIEWithTimeFrozen != InSettings.bPIEWithTimeFrozen)
	{
		bPIEWithTimeFrozen = InSettings.bPIEWithTimeFrozen;
		bChanged = true;
	}

	if (bUseOverrideLightAngle != InSettings.bUseOverrideLightAngle)
	{
		bUseOverrideLightAngle = InSettings.bUseOverrideLightAngle;
		bChanged = true;
	}

	if (InSettings.OverrideLightAngle.Pitch != OverrideLightAngle.Pitch || InSettings.OverrideLightAngle.Yaw != OverrideLightAngle.Yaw || InSettings.OverrideLightAngle.Roll != OverrideLightAngle.Roll)
	{
		OverrideLightAngle = InSettings.OverrideLightAngle;
		bChanged = true;
	}

	if (bTimeChanged)
	{
		SpecificTimeOfDayEditingString = FString::Printf(TEXT("%02d:%02d"), (int32)SpecificTimeOfDayEditing, (int32)(SpecificTimeOfDayEditing * 60.0f - (float)(int32)SpecificTimeOfDayEditing * 60.0f));
	}

	if (bChanged && LastEnabledInhibitor == nullptr)
	{
		UpdatePhaseLengths();
		UpdateLighting(0.0f);
	}
}

void AFortTimeOfDayManager::SetEditorWeatherSettings(const FTimeOfDayEditorWeatherSettings& InSettings)
{
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld())
	{
		UClass* NewWeatherClass = InSettings.WeatherComponentOverride.LoadSynchronous();
		UClass* OldWeatherClass = WeatherComponent ? WeatherComponent->GetClass() : nullptr;

		if (OldWeatherClass != NewWeatherClass)
		{
			if (WeatherComponent)
			{
				if (WeatherComponent != OriginalWeatherComponent)
				{
					WeatherComponent->DestroyComponent(false);
					WeatherComponent = nullptr;
				}
			}

			if (NewWeatherClass)
			{
				WeatherComponent = NewObject<UFortTimeOfDayWeatherComponent>(this, NewWeatherClass);
				WeatherComponent->RegisterComponent();
			}
		}

		if (!WeatherComponent && OriginalWeatherComponent)
		{
			WeatherComponent = OriginalWeatherComponent;
		}

		if (WeatherComponent)
		{
			WeatherComponent->ApplyEditorWeatherSettings(InSettings);
		}

		UpdatePhaseLengths();
		UpdateLighting(0.0f);
	}
}

void AFortTimeOfDayManager::SetVisibleInEditor(bool bVisible)
{
	SetTimeOfDayManagerVisibility(bVisible);
	SetIsTemporarilyHiddenInEditor(!bVisible);
	bHiddenEdLevel = !bVisible;
}

void AFortTimeOfDayManager::UpdateHiddenEditorViews()
{
	if (GEditor)
	{
		uint64 NewHiddenEditorViews = 0;

		const TArray<FEditorViewportClient*>& ViewportClients = GEditor->GetAllViewportClients();
		for (int32 ViewportIndex = 0; ViewportIndex < ViewportClients.Num(); ++ViewportIndex)
		{
			if (ViewportClients[ViewportIndex] && !ViewportClients[ViewportIndex]->IsPerspective())
			{
				NewHiddenEditorViews |= (uint64)1 << ViewportIndex;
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

void AFortTimeOfDayManager::SetSpecificTimeOfDayInEditor(float NewTimeOfDayInEditor)
{
#if WITH_EDITORONLY_DATA
	float WrappedTimeOfDay = FMath::Fmod(NewTimeOfDayInEditor, 24.0f);
	if (WrappedTimeOfDay < 0.0f)
	{
		WrappedTimeOfDay += 24.0f;
	}

	SpecificTimeOfDayEditing = FMath::Max(WrappedTimeOfDay, 0.0f);
	UpdateLighting(0.0f);
#endif
}

void AFortTimeOfDayManager::SetUseSpecificTimeOfDayEditing(bool bShouldUseSpecificTimeOfDay)
{
#if WITH_EDITORONLY_DATA
	bUseSpecificTimeOfDayEditing = bShouldUseSpecificTimeOfDay;
#endif
}
