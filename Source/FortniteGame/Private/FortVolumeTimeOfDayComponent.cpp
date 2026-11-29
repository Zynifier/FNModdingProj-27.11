// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortVolumeTimeOfDayComponent.h"
#include "FortniteGame.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "CollisionShape.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "UObject/UObjectHash.h"
#include "GameFramework/Info.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkyLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "DaySequenceModifierComponent.h"
#include "GameplayEventRouterSubsystem.h"
#include "FortDaySequenceActor.h"
#include "FortGameplayEventMessageTags.h"
#include "FortTimeOfDayManager.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortWorldSettings.h"
#include "Athena/FortGameStateAthena.h"
#include "Athena/FortPlaylistAthena.h"
#include "Athena/Modifiers/FortAthenaMutator_TODOverride.h"
#include "Building/FortSpatialGameplayInterface.h"
#include "Building/FortVolumeManager.h"
#include "Building/SpatialGameplay/FortSpatialGameplayLibrary.h"
#include "Player/FortPlayerControllerSpectating.h"
#include "Player/FortPlayerControllerZone.h"
#include "Player/FortPlayerState.h"

static TScriptInterface<IFortTimeOfDayManagerInterface> GetGlobalTimeOfDayManager(const UObject* WorldContextObject)
{
	if (AFortGameStateBase* GameState = Cast<AFortGameStateBase>(UGameplayStatics::GetGameState(WorldContextObject)))
	{
		return GameState->GetTimeOfDayManager();
	}
	return TScriptInterface<IFortTimeOfDayManagerInterface>();
}

static bool IsFollowedByLocalSpectator(const APlayerState* PlayerState)
{
	UWorld* World = GEngine->GetWorldFromContextObject(PlayerState, EGetWorldErrorMode::LogAndReturnNull);
	if (World == nullptr || PlayerState == nullptr)
	{
		return false;
	}

	AFortPlayerControllerSpectating* SpectatorPC = Cast<AFortPlayerControllerSpectating>(World->GetFirstPlayerController());
	return SpectatorPC && SpectatorPC->GetFollowedPlayer() == PlayerState;
}

static bool IsLocalViewTarget(const APlayerState* PlayerState)
{
	UWorld* World = GEngine->GetWorldFromContextObject(PlayerState, EGetWorldErrorMode::LogAndReturnNull);
	if (World == nullptr || PlayerState == nullptr)
	{
		return false;
	}

	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (PlayerController == nullptr)
	{
		return false;
	}

	APlayerState* ViewedPlayerState = PlayerController->PlayerState;
	if (APawn* ViewTargetPawn = Cast<APawn>(PlayerController->GetViewTarget()))
	{
		if (APlayerState* ViewTargetPlayerState = ViewTargetPawn->GetPlayerState())
		{
			ViewedPlayerState = ViewTargetPlayerState;
		}
	}

	return PlayerController->IsLocalController() && ViewedPlayerState == PlayerState;
}

UFortVolumeTimeOfDayComponent::UFortVolumeTimeOfDayComponent()
{
	SetIsReplicatedByDefault(true);
	TimeOfDayManager = nullptr;
	TimeOfDayConfig.bShouldOverrideTimeOfDay = false;
	TimeOfDayConfig.bUseRandomTimeOfDay = false;
	bIsOverridingTimeOfDay = false;
	bSplitscreenUseOverrideTODClass = true;
}

void UFortVolumeTimeOfDayComponent::ApplyInhibitorFogOverrides(float FogDensity, FLinearColor FogColor)
{
	if (AFortTimeOfDayManager* FortTimeOfDayManager = Cast<AFortTimeOfDayManager>(TimeOfDayManager.GetObject()))
	{
		FTimeOfDayDirectOverrides InhibitorOverrides;
		InhibitorOverrides.bOverrideFogStartDistance = true;
		InhibitorOverrides.OverriddenFogStartDistance = AFortAthenaMutator_TODOverride::GetFogStartDistance();
		InhibitorOverrides.bOverrideFogDensity = true;
		InhibitorOverrides.OverriddenFogDensity = FogDensity;
		InhibitorOverrides.bOverrideFogColor = true;
		InhibitorOverrides.OverriddenFogColor = FogColor;
		FortTimeOfDayManager->SetInhibitorFogOverrides(InhibitorOverrides);
	}
}

void UFortVolumeTimeOfDayComponent::ApplyTimeOfDayComponentSettings(bool bShouldSwitch)
{
	if (bShouldSwitch)
	{
		SwitchToLocalTODManager();
	}
}

void UFortVolumeTimeOfDayComponent::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		AFortGameStateAthena* GameState = World->GetGameState<AFortGameStateAthena>();
		if (GameState && GetNetMode() != NM_DedicatedServer)
		{
			GameState->OnTimeOfDayManagerChanged.AddUObject(this, &UFortVolumeTimeOfDayComponent::HandleGlobalTimeOfDayManagerChanged);
		}
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		if (UWorld* World = GetWorld())
		{
			if (APlayerController* PlayerController = GEngine->GetFirstLocalPlayerController(World))
			{
				if (AFortPlayerControllerSpectating* SpectatorPC = Cast<AFortPlayerControllerSpectating>(PlayerController))
				{
					SpectatorPC->OnFollowedPlayerChanged.AddDynamic(this, &UFortVolumeTimeOfDayComponent::SpectatorFollowedPlayerChanged);
				}
				else if (AFortPlayerControllerZone* ZonePC = Cast<AFortPlayerControllerZone>(PlayerController))
				{
					ZonePC->GetOnViewTargetChangedDelegate().AddUObject(this, &UFortVolumeTimeOfDayComponent::HandleViewTargetChanged);
				}
			}

			if (bDirectlyTrackLocalViewTarget || bDirectlyTrackLocalCameraPosition)
			{
				World->GetTimerManager().SetTimer(LocalTrackingTimerHandle, this, &UFortVolumeTimeOfDayComponent::UpdateLocalTracking, LocalTrackingTickRate, true);
			}
			else
			{
				PlayerEnteredSpatialGameplayActorHandle = UGameplayEventRouterSubsystem::StartListeningToGlobalEventBackwardCompatible<FPlayerEnterSpatialActorContext>(this, FFortGameplayEventMessageTags::Get().EventMessage_Component_Playspace_PlayerEnteredSpatialActor, this, &UFortVolumeTimeOfDayComponent::PlayerEnteredSpatialGameplayActor, nullptr, true);
				PlayerExitedSpatialGameplayActorHandle = UGameplayEventRouterSubsystem::StartListeningToGlobalEventBackwardCompatible<FPlayerExitSpatialActorContext>(this, FFortGameplayEventMessageTags::Get().EventMessage_Component_Playspace_PlayerExitedSpatialActor, this, &UFortVolumeTimeOfDayComponent::PlayerExitedSpatialGameplayActor, nullptr, true);
			}
		}
	}
}

void UFortVolumeTimeOfDayComponent::CreateLocalTimeOfDayManager()
{
	if (TimeOfDayManager)
	{
		if (AActor* TimeOfDayManagerActor = Cast<AActor>(TimeOfDayManager.GetObject()))
		{
			TimeOfDayManagerActor->Destroy(true, true);
		}
		TimeOfDayManager = nullptr;
		MARK_PROPERTY_DIRTY_FROM_NAME(UFortVolumeTimeOfDayComponent, TimeOfDayManager, this);
		if (AActor* Owner = GetOwner())
		{
			Owner->ForceNetUpdate();
		}
	}

	UWorld* World = GetWorld();
	if (World == nullptr || World->bIsTearingDown)
	{
		return;
	}

	AFortWorldSettings* WorldSettings = Cast<AFortWorldSettings>(World->GetWorldSettings(false, true));
	if (WorldSettings && WorldSettings->bDisableAllTimeOfDayManagers)
	{
		return;
	}

	const TScriptInterface<IFortTimeOfDayManagerInterface> GlobalTimeOfDayManager = GetGlobalTimeOfDayManager(World);
	if (Cast<AFortDaySequenceActor>(GlobalTimeOfDayManager.GetObject()))
	{
		OnRep_TimeOfDayManager();
		return;
	}

	if (!OverrideTODClass.Get() && !OverrideTODClass.IsNull())
	{
		OverrideTODClass.LoadSynchronous();
	}

	UClass* TimeOfDayManagerClass = nullptr;
	if (OverrideTODClass.Get())
	{
		TimeOfDayManagerClass = OverrideTODClass.Get();
	}
	else if (UFortPlaylistAthena* Playlist = UFortPlaylistAthena::GetCurrentPlaylist(World, false))
	{
		TimeOfDayManagerClass = Playlist->GetDefaultCreativeTimeOfDayManagerClass();
	}

	if (TimeOfDayManagerClass == nullptr && GlobalTimeOfDayManager)
	{
		TimeOfDayManagerClass = GlobalTimeOfDayManager.GetObject()->GetClass();
	}

	if (TimeOfDayManagerClass == nullptr || TimeOfDayManagerClass->IsChildOf(ADaySequenceActor::StaticClass()))
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParameters.Owner = GetOwner();
	SpawnParameters.ObjectFlags = RF_Transient;
	TimeOfDayManager = World->SpawnActor(TimeOfDayManagerClass, nullptr, nullptr, SpawnParameters);
	MARK_PROPERTY_DIRTY_FROM_NAME(UFortVolumeTimeOfDayComponent, TimeOfDayManager, this);
	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}

	if (TimeOfDayManager)
	{
		TimeOfDayManager->SetTimeOfDayManagerVisibility(false);
		OnRep_TimeOfDayManager();
	}
	else
	{
		UE_LOG(LogFortDayNight, Warning, TEXT("Time of Day manager failed to be created for the FortTimeOfDayComponent"));
	}
}

void UFortVolumeTimeOfDayComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		Super::EndPlay(EndPlayReason);
		return;
	}

	if (UWorld* World = GetWorld())
	{
		APlayerController* PlayerController = GEngine->GetFirstLocalPlayerController(World);
		if (AFortPlayerControllerSpectating* SpectatorPC = Cast<AFortPlayerControllerSpectating>(PlayerController))
		{
			SpectatorPC->OnFollowedPlayerChanged.RemoveAll(this);
		}
		else
		{
			if (AFortPlayerControllerZone* ZonePC = Cast<AFortPlayerControllerZone>(PlayerController))
			{
				ZonePC->GetOnViewTargetChangedDelegate().RemoveAll(this);
			}
			SwitchToGlobalTODManager();
		}

		if (AFortGameStateBase* GameState = World->GetGameState<AFortGameStateBase>())
		{
			GameState->OnTimeOfDayManagerChanged.RemoveAll(this);
		}

		World->GetTimerManager().ClearTimer(LocalTrackingTimerHandle);
	}

	if (DaySequenceModifierComponent)
	{
		DaySequenceModifierComponent->DestroyComponent();
		DaySequenceModifierComponent = nullptr;
	}

	if (OverridePostProcessComponent)
	{
		OverridePostProcessComponent->DestroyComponent();
		OverridePostProcessComponent = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

TScriptInterface<IFortTimeOfDayManagerInterface> UFortVolumeTimeOfDayComponent::GetTimeOfDayManager(AActor* TimeOfDayComponentOwner)
{
	if (TimeOfDayComponentOwner)
	{
		if (UFortVolumeTimeOfDayComponent* TimeOfDayComponent = TimeOfDayComponentOwner->FindComponentByClass<UFortVolumeTimeOfDayComponent>())
		{
			return TimeOfDayComponent->TimeOfDayManager;
		}
	}
	return TScriptInterface<IFortTimeOfDayManagerInterface>();
}

TScriptInterface<IFortTimeOfDayManagerInterface> UFortVolumeTimeOfDayComponent::GetVolumeTimeOfDayManager() const
{
	return TimeOfDayManager;
}

void UFortVolumeTimeOfDayComponent::HandleGlobalTimeOfDayManagerChanged(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager)
{
	if (DaySequenceModifierComponent && DaySequenceModifierComponent->GetOwner() != NewTimeOfDayManager.GetObject())
	{
		DaySequenceModifierComponent->DestroyComponent();
		DaySequenceModifierComponent = nullptr;
	}

	if (OverridePostProcessComponent && OverridePostProcessComponent->GetOwner() != NewTimeOfDayManager.GetObject())
	{
		OverridePostProcessComponent->DestroyComponent();
		OverridePostProcessComponent = nullptr;
	}

	OnRep_TimeOfDayConfig();
}

void UFortVolumeTimeOfDayComponent::HandleViewTargetChanged()
{
	OnRep_TimeOfDayConfig();
}

void UFortVolumeTimeOfDayComponent::MutatorSettingsChanged(const FPropertyOverrideData& OverrideData)
{
}

void UFortVolumeTimeOfDayComponent::OnRep_DaySequenceModifierData()
{
	OnRep_TimeOfDayConfig();
}

void UFortVolumeTimeOfDayComponent::OnRep_TimeOfDayConfig()
{
	if (!bUseEditorOverrideData && !TimeOfDayConfig.bShouldOverrideTimeOfDay)
	{
		AFortTimeOfDayManager* FortTimeOfDayManager = Cast<AFortTimeOfDayManager>(TimeOfDayManager.GetObject());
		if (FortTimeOfDayManager && FortTimeOfDayManager->HasInhibitors())
		{
			SwitchToLocalTODManager();
		}
		else
		{
			SwitchToGlobalTODManager();
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	AActor* Owner = GetOwner();
	IFortSpatialGameplayInterface* SpatialGameplayInterface = Owner ? Cast<IFortSpatialGameplayInterface>(Owner) : nullptr;
	if (SpatialGameplayInterface == nullptr)
	{
		ensureMsgf(false, TEXT("%s: Expecting the owner to implement the FortSpatialGameplayInterface. Owner is %s"), *FString(__FUNCTION__), *GetNameSafe(GetOwner()));
		return;
	}

	const bool bDirectlyTrackLocal = bDirectlyTrackLocalViewTarget || bDirectlyTrackLocalCameraPosition;
	bool bIsUsingDroneCamera = false;
	AActor* ViewTarget = nullptr;
	bool bFollowedPlayerIsInside = false;

	APlayerController* PlayerController = GEngine->GetFirstLocalPlayerController(World);
	AFortPlayerControllerSpectating* SpectatorPC = Cast<AFortPlayerControllerSpectating>(PlayerController);
	if (IsValid(SpectatorPC))
	{
		bIsUsingDroneCamera = SpectatorPC->IsUsingDroneCamera();
		ViewTarget = SpectatorPC->GetFollowedPlayerViewTarget(false);
		if (!IsValid(ViewTarget))
		{
			if (!bDirectlyTrackLocal)
			{
				AFortVolumeManager* VolumeManager = AFortVolumeManager::GetVolumeManagerForWorldContext(this);
				if (IsValid(VolumeManager) && SpatialGameplayInterface->IsPlayerInSpatialGameplayArea(SpectatorPC->GetFollowedPlayer()))
				{
					bFollowedPlayerIsInside = true;
				}
			}
			ViewTarget = SpectatorPC->GetViewTarget();
		}
	}

	if (!IsValid(ViewTarget) && PlayerController)
	{
		ViewTarget = PlayerController->GetViewTarget();
	}

	APlayerState* ViewTargetPlayerState = nullptr;
	if (IsValid(ViewTarget))
	{
		if (APawn* ViewTargetPawn = Cast<APawn>(ViewTarget))
		{
			ViewTargetPlayerState = ViewTargetPawn->GetPlayerState();
		}
		else if (APlayerController* ViewTargetController = Cast<APlayerController>(ViewTarget))
		{
			ViewTargetPlayerState = ViewTargetController->PlayerState;
		}
	}

	bool bShouldUseLocalTimeOfDayManager = false;
	if (bDirectlyTrackLocal)
	{
		const FCollisionShape OverlapShape = FCollisionShape::MakeSphere(LocalTrackingOverlapRadius);
		if (bDirectlyTrackLocalViewTarget && !bIsUsingDroneCamera && IsValid(ViewTarget) && SpatialGameplayInterface->OverlapsSpatialGameplayArea(ViewTarget->GetActorLocation(), OverlapShape))
		{
			bShouldUseLocalTimeOfDayManager = true;
		}
		else if (bFollowedPlayerIsInside)
		{
			bShouldUseLocalTimeOfDayManager = true;
		}
		else if ((bDirectlyTrackLocalCameraPosition || bIsUsingDroneCamera) && IsValid(PlayerController))
		{
			FVector ViewLocation;
			FRotator ViewRotation;
			PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
			bShouldUseLocalTimeOfDayManager = SpatialGameplayInterface->OverlapsSpatialGameplayArea(ViewLocation, OverlapShape);
		}
	}
	else
	{
		if ((IsValid(ViewTarget) && SpatialGameplayInterface->IsActorInSpatialGameplayArea(ViewTarget))
			|| (IsValid(ViewTargetPlayerState) && SpatialGameplayInterface->IsActorInSpatialGameplayArea(ViewTargetPlayerState)))
		{
			bShouldUseLocalTimeOfDayManager = true;
		}
		else
		{
			bShouldUseLocalTimeOfDayManager = bFollowedPlayerIsInside;
		}
	}

	if (bShouldUseLocalTimeOfDayManager)
	{
		SwitchToLocalTODManager();
	}
	else
	{
		SwitchToGlobalTODManager();
	}
}

void UFortVolumeTimeOfDayComponent::OnRep_TimeOfDayManager()
{
	if (TimeOfDayManager || Cast<AFortDaySequenceActor>(GetGlobalTimeOfDayManager(this).GetObject()))
	{
		SetupLocalTODManager();
	}
	else
	{
		TeardownLocalTODManager();
	}

	OnTimeOfDayManagerChanged.Broadcast(TimeOfDayManager);
}

void UFortVolumeTimeOfDayComponent::PlayerEnteredSpatialGameplayActor(FEventMessageTag Channel, const FPlayerEnterSpatialActorContext& PlayerEnterSpatialActorContext)
{
	AFortTimeOfDayManager* FortTimeOfDayManager = Cast<AFortTimeOfDayManager>(TimeOfDayManager.GetObject());
	if (bUseEditorOverrideData || TimeOfDayConfig.bShouldOverrideTimeOfDay || (FortTimeOfDayManager && FortTimeOfDayManager->HasInhibitors()))
	{
		const bool bIsOwnerSpatialActor = PlayerEnterSpatialActorContext.SpatialGameplayInterfaceActor == GetOwner();
		const bool bIsLocalPlayer = IsLocalViewTarget(PlayerEnterSpatialActorContext.EnteringPlayerState) || IsFollowedByLocalSpectator(PlayerEnterSpatialActorContext.EnteringPlayerState);
		if (bIsOwnerSpatialActor && bIsLocalPlayer)
		{
			SwitchToLocalTODManager();
		}
	}
}

void UFortVolumeTimeOfDayComponent::PlayerExitedSpatialGameplayActor(FEventMessageTag Channel, const FPlayerExitSpatialActorContext& PlayerExitSpatialActorContext)
{
	const bool bIsOwnerSpatialActor = PlayerExitSpatialActorContext.SpatialGameplayInterfaceActor == GetOwner();
	const bool bIsLocalPlayer = IsLocalViewTarget(PlayerExitSpatialActorContext.ExitingPlayerState) || IsFollowedByLocalSpectator(PlayerExitSpatialActorContext.ExitingPlayerState);
	if (bIsOwnerSpatialActor && bIsLocalPlayer)
	{
		IFortSpatialGameplayInterface* SpatialGameplayInterface = UFortSpatialGameplayLibrary::GetSpatialGameplayInterfaceForActorWithComponent(PlayerExitSpatialActorContext.ExitingPlayerState, UFortVolumeTimeOfDayComponent::StaticClass());
		UFortVolumeTimeOfDayComponent* NextTimeOfDayComponent = static_cast<UFortVolumeTimeOfDayComponent*>(UFortSpatialGameplayLibrary::GetComponentFromSpatialGameplayInterface(SpatialGameplayInterface, UFortVolumeTimeOfDayComponent::StaticClass()));
		if (NextTimeOfDayComponent == nullptr || NextTimeOfDayComponent == this)
		{
			SwitchToGlobalTODManager();
		}
		else
		{
			NextTimeOfDayComponent->SwitchToLocalTODManager();
		}
	}
}

#if WITH_EDITOR
void UFortVolumeTimeOfDayComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if ((PropertyName == GET_MEMBER_NAME_STRING_CHECKED(UFortVolumeTimeOfDayComponent, LightIntensityOverride) && bOverrideLightIntensity)
		|| (PropertyName == GET_MEMBER_NAME_STRING_CHECKED(UFortVolumeTimeOfDayComponent, LightColorOverride) && bOverrideLightColor)
		|| (PropertyName == GET_MEMBER_NAME_STRING_CHECKED(UFortVolumeTimeOfDayComponent, FogDensityOverride) && bOverrideFogDensity)
		|| (PropertyName == GET_MEMBER_NAME_STRING_CHECKED(UFortVolumeTimeOfDayComponent, FogColorOverride) && bOverrideFogColor)
		|| (PropertyName == GET_MEMBER_NAME_STRING_CHECKED(UFortVolumeTimeOfDayComponent, PostProcessOverride) && bOverridePostProcess))
	{
		bUseEditorOverrideData = true;
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void UFortVolumeTimeOfDayComponent::SetupLocalTODManager()
{
	AActor* Owner = GetOwner();
	if (Owner == nullptr || Cast<IFortSpatialGameplayInterface>(Owner) == nullptr)
	{
		ensureMsgf(false, TEXT("%s: Expecting the owner to implement the FortSpatialGameplayInterface. Owner is %s"), *FString(__FUNCTION__), *GetNameSafe(GetOwner()));
	}

	OnRep_TimeOfDayConfig();
}

void UFortVolumeTimeOfDayComponent::SpectatorFollowedPlayerChanged(AFortPlayerControllerSpectating* SpectatorPC, AFortPlayerState* NewFollowedPlayer)
{
	OnRep_TimeOfDayConfig();
}

void UFortVolumeTimeOfDayComponent::SwitchToGlobalTODManager()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if ((TimeOfDayManager && TimeOfDayManager->IsVisible()) || DaySequenceModifierData.bIsModifierEnabled)
	{
		if (TimeOfDayManager)
		{
			const bool bPostProcessMaterialEnabled = TimeOfDayManager->IsPostProcessMaterialEnabled();
			TimeOfDayManager->SetTimeOfDayManagerVisibility(false);
			UE_LOG(LogFortDayNight, Verbose, TEXT("Local Time of Day manager turned off(%p)"), TimeOfDayManager.GetObject());

			const TScriptInterface<IFortTimeOfDayManagerInterface> GlobalTimeOfDayManager = GetGlobalTimeOfDayManager(this);
			if (GlobalTimeOfDayManager)
			{
				GlobalTimeOfDayManager->SetTimeOfDayManagerVisibility(true);
				GlobalTimeOfDayManager->SetPostProcessMaterialEnabled(bPostProcessMaterialEnabled);
				UE_LOG(LogFortDayNight, Verbose, TEXT("Global Time of Day manager turned on(%p)"), GlobalTimeOfDayManager.GetObject());
			}
		}
		else
		{
			const TScriptInterface<IFortTimeOfDayManagerInterface> GlobalTimeOfDayManager = GetGlobalTimeOfDayManager(this);
			if (Cast<AFortDaySequenceActor>(GlobalTimeOfDayManager.GetObject()) && DaySequenceModifierComponent)
			{
				if (OverridePostProcessComponent)
				{
					OverridePostProcessComponent->SetVisibility(false);
					OverridePostProcessComponent->bEnabled = false;
					OverridePostProcessComponent->DestroyComponent();
					OverridePostProcessComponent = nullptr;
				}

				DaySequenceModifierComponent->DisableModifier();
				DaySequenceModifierData.bIsModifierEnabled = false;
			}
		}
	}
}

void UFortVolumeTimeOfDayComponent::SwitchToLocalTODManager()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (!TimeOfDayManager)
	{
		const TScriptInterface<IFortTimeOfDayManagerInterface> GlobalTimeOfDayManager = GetGlobalTimeOfDayManager(this);
		AFortDaySequenceActor* DaySequenceActor = Cast<AFortDaySequenceActor>(GlobalTimeOfDayManager.GetObject());
		if (DaySequenceActor == nullptr)
		{
			return;
		}

		if (DaySequenceModifierComponent == nullptr)
		{
			DaySequenceModifierComponent = Cast<UDaySequenceModifierComponent>(DaySequenceActor->AddComponentByClass(UDaySequenceModifierComponent::StaticClass(), false, FTransform::Identity, false));
			if (DaySequenceModifierComponent)
			{
				DaySequenceModifierComponent->SetUseVolume(false);
				DaySequenceModifierComponent->BindToDaySequenceActor(DaySequenceActor);
			}
		}

		if (ensure(DaySequenceModifierComponent != nullptr))
		{
			DaySequenceModifierComponent->ResetOverrides();

			if (DaySequenceOverride)
			{
				DaySequenceModifierComponent->SetUserDaySequence(DaySequenceOverride);
			}

			const FTimeOfDayDirectOverrides& Overrides = DaySequenceModifierData.Overrides;
			if (Overrides.bOverrideLightIntensity)
			{
				DaySequenceModifierComponent->AddScalarOverride(DaySequenceActor->GetDirectionalLightComponent(), FName("Intensity"), Overrides.OverriddenLightIntensity);
			}

			if (Overrides.bOverrideLightColor)
			{
				DaySequenceModifierComponent->AddColorOverride(DaySequenceActor->GetDirectionalLightComponent(), FName("LightColor"), Overrides.OverriddenLightColor);
			}

			if (Overrides.bOverrideSkyLightIntensity)
			{
				DaySequenceModifierComponent->AddScalarOverride(DaySequenceActor->GetSkyLightComponent(), FName("Intensity"), Overrides.OverriddenSkyLightIntensity);
			}

			if (Overrides.bOverrideSkyLightColor)
			{
				DaySequenceModifierComponent->AddColorOverride(DaySequenceActor->GetSkyLightComponent(), FName("LightColor"), Overrides.OverriddenSkyLightColor);
			}

			if (Overrides.bOverrideFogDensity)
			{
				DaySequenceModifierComponent->AddScalarOverride(DaySequenceActor->GetHeightFogComponent(), FName("FogDensity"), Overrides.OverriddenFogDensity);
			}

			if (Overrides.bOverrideFogColor)
			{
				DaySequenceModifierComponent->AddColorOverride(DaySequenceActor->GetHeightFogComponent(), FName("VolumetricFogAlbedo"), Overrides.OverriddenFogColor);
			}

			if (Overrides.bOverrideFogStartDistance)
			{
				DaySequenceModifierComponent->AddScalarOverride(DaySequenceActor->GetHeightFogComponent(), FName("StartDistance"), Overrides.OverriddenFogStartDistance);
			}

			if (DaySequenceModifierData.TimeOfDay >= 0.f)
			{
				if (ensure(DaySequenceModifierData.TimeOfDaySpeed == 0.f))
				{
					DaySequenceModifierComponent->AddStaticTimeOfDayOverride(DaySequenceActor, DaySequenceModifierData.TimeOfDay);
				}
			}

			UPostProcessComponent* PostProcessComponentTemplate = nullptr;
			if (UClass* PostProcessActorClass = Overrides.OverriddenPostProcessActorClass)
			{
				TArray<UObject*> PostProcessActorSubobjects;
				GetObjectsWithOuter(PostProcessActorClass, PostProcessActorSubobjects);
				for (UObject* PostProcessActorSubobject : PostProcessActorSubobjects)
				{
					if (PostProcessActorSubobject && PostProcessActorSubobject->IsA<UPostProcessComponent>())
					{
						PostProcessComponentTemplate = static_cast<UPostProcessComponent*>(PostProcessActorSubobject);
						break;
					}
				}

				if (PostProcessComponentTemplate == nullptr)
				{
					UE_LOG(LogFortDayNight, Warning, TEXT("UFortVolumeTimeOfDayComponent::SwitchToLocalTODManager: We were given a post-process actor class that didn't have a post-process component in it!  No post-process will be used."));
				}
			}

			if (PostProcessComponentTemplate)
			{
				if (OverridePostProcessComponent == nullptr)
				{
					OverridePostProcessComponent = NewObject<UPostProcessComponent>(DaySequenceActor);
					DaySequenceActor->AddInstanceComponent(OverridePostProcessComponent);
					OverridePostProcessComponent->SetupAttachment(DaySequenceActor->GetRootComponent());
					OverridePostProcessComponent->RegisterComponent();
					OverridePostProcessComponent->Priority = TNumericLimits<float>::Max();
					OverridePostProcessComponent->bUnbound = true;
					OverridePostProcessComponent->BlendWeight = 1.f;
				}

				if (ensure(OverridePostProcessComponent != nullptr))
				{
					OverridePostProcessComponent->Settings = PostProcessComponentTemplate->Settings;
					OverridePostProcessComponent->SetVisibility(true);
				}
			}
			else if (OverridePostProcessComponent)
			{
				OverridePostProcessComponent->SetVisibility(false);
				OverridePostProcessComponent->bEnabled = false;
				OverridePostProcessComponent->DestroyComponent();
				OverridePostProcessComponent = nullptr;
			}

			DaySequenceModifierComponent->EnableModifier();
			DaySequenceModifierData.bIsModifierEnabled = true;
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (!UKismetSystemLibrary::IsSplitScreen(World) || bSplitscreenUseOverrideTODClass)
	{
		bool bPostProcessMaterialEnabled = true;
		for (TActorIterator<AInfo> It(World); It; ++It)
		{
			AInfo* Info = *It;
			if (Info->GetClass()->ImplementsInterface(UFortTimeOfDayManagerInterface::StaticClass()))
			{
				TScriptInterface<IFortTimeOfDayManagerInterface> OtherTimeOfDayManager(Info);
				if (OtherTimeOfDayManager != TimeOfDayManager && IsValid(Info))
				{
					bPostProcessMaterialEnabled &= OtherTimeOfDayManager->IsPostProcessMaterialEnabled();
					OtherTimeOfDayManager->SetTimeOfDayManagerVisibility(false);
				}
			}
		}

		TimeOfDayManager->SetTimeOfDayManagerVisibility(true);
		TimeOfDayManager->SetPostProcessMaterialEnabled(bPostProcessMaterialEnabled);
		UE_LOG(LogFortDayNight, Verbose, TEXT("Local Time of Day manager turned on(%p)"), TimeOfDayManager.GetObject());
	}
}

void UFortVolumeTimeOfDayComponent::TeardownLocalTODManager()
{
	AActor* Owner = GetOwner();
	if (Owner && Cast<IFortSpatialGameplayInterface>(Owner))
	{
		if (GetNetMode() != NM_DedicatedServer)
		{
			if (AFortVolumeManager* VolumeManager = AFortVolumeManager::GetVolumeManagerForWorldContext(this))
			{
				VolumeManager->OnPlayerEnterVolumeInternal.RemoveAll(this);
				VolumeManager->OnPlayerExitVolumeInternal.RemoveAll(this);
			}
		}
	}
	else
	{
		ensureMsgf(false, TEXT("%s: Expecting the owner to implement the FortSpatialGameplayInterface. Owner is %s"), *FString(__FUNCTION__), *GetNameSafe(GetOwner()));
	}
}

TScriptInterface<IFortTimeOfDayManagerInterface> UFortVolumeTimeOfDayComponent::TryGetTimeOfDayManager(AActor* TimeOfDayComponentOwner)
{
	if (TimeOfDayComponentOwner)
	{
		if (UFortVolumeTimeOfDayComponent* TimeOfDayComponent = TimeOfDayComponentOwner->FindComponentByClass<UFortVolumeTimeOfDayComponent>())
		{
			if (TimeOfDayComponent->TimeOfDayManager && TimeOfDayComponent->TimeOfDayManager->IsVisible())
			{
				return TimeOfDayComponent->TimeOfDayManager;
			}
			return TScriptInterface<IFortTimeOfDayManagerInterface>();
		}
	}
	return TScriptInterface<IFortTimeOfDayManagerInterface>();
}

void UFortVolumeTimeOfDayComponent::UpdateLocalTracking()
{
	OnRep_TimeOfDayConfig();
}

void UFortVolumeTimeOfDayComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UFortVolumeTimeOfDayComponent, TimeOfDayManager, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UFortVolumeTimeOfDayComponent, TimeOfDayConfig, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UFortVolumeTimeOfDayComponent, DaySequenceModifierData, Params);
}
