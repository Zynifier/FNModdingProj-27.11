// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortWorldSettings.h"
#include "Engine/World.h"
#include "FortGameMode.h"
#include "FortTimeOfDayManagerInterface.h"
#include "GameData/FortTimeOfDayData.h"
#include "GameFramework/Info.h"
#include "HAL/IConsoleManager.h"
#include "LevelOverlay/FortLevelOverlayManager.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

static TAutoConsoleVariable<int32> CVarAllowLevelOverlays(TEXT("Fort.AllowLevelOverlays"), 1, TEXT("Whether to allow overlay levels for existing levels."));

static TSubclassOf<AInfo> LoadTimeOfDayManagerClass(const TSoftClassPtr<AInfo>& SoftClass)
{
	TSubclassOf<AInfo> LoadedClass = nullptr;
	if (!SoftClass.IsNull())
	{
		LoadedClass = SoftClass.Get();
		if (!LoadedClass)
		{
			LoadedClass = Cast<UClass>(SoftClass.ToSoftObjectPath().TryLoad());
			ensureMsgf(LoadedClass, TEXT("Failed to load asset class %s"), *SoftClass.ToString());
		}
	}
	return LoadedClass;
}

AFortWorldSettings::AFortWorldSettings(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bShowTimeOfDayManager = true;
	bEditableTimeOfDayManager = false;
	bSpawnTimeOfDayManager = true;
	bDisableAllTimeOfDayManagers = false;
	bDisableGlobalWeatherEvents = false;
	WorldTimeOfDayManagerRotationZ = 0.0f;
	TimeOfDayManager = nullptr;
	bReplicates = false;

	static ConstructorHelpers::FObjectFinderOptional<UDataTable> WorldSettingsOverrideTable(TEXT("/Game/Balance/DataTables/WorldSettingsOverride.WorldSettingsOverride"));
	OverrideDataTable = WorldSettingsOverrideTable.Get();
}

void AFortWorldSettings::DisableAllTimeOfDayManagers(bool bState)
{
	if (HasAuthority() && !GetIsReplicated())
	{
		SetReplicates(true);
	}

	bDisableAllTimeOfDayManagers = bState;
	MARK_PROPERTY_DIRTY_FROM_NAME(AFortWorldSettings, bDisableAllTimeOfDayManagers, this);
}

TScriptInterface<IFortTimeOfDayManagerInterface> AFortWorldSettings::CreateTimeOfDayManager()
{
	if (GetLocalRole() != ROLE_Authority)
	{
		return nullptr;
	}

	UWorld* World = GetWorld();
	if (!World || !World->IsInitialized() || !IFortTimeOfDayManagerInterface::ShouldHaveTimeOfDayManagerInWorld(World) || !bSpawnTimeOfDayManager || bDisableAllTimeOfDayManagers || !IsInPersistentLevel() || World->WorldType == EWorldType::Inactive)
	{
		return nullptr;
	}

	TSubclassOf<AInfo> TimeOfDayManagerClass = nullptr;
	if (AFortGameMode* FortGameMode = Cast<AFortGameMode>(World->GetAuthGameMode()))
	{
		TimeOfDayManagerClass = FortGameMode->GetTimeOfDayManagerClass();
		if (!TimeOfDayManagerClass)
		{
			const FGameplayTagContainer& GameContextTags = FortGameMode->GetGameContextTags();
			if (UFortTimeOfDayData* FortTimeOfDayData = UFortTimeOfDayData::Get())
			{
				const TSoftClassPtr<AInfo> GameContextTimeOfDayManager = FortTimeOfDayData->GetTimeOfDayManagerForGameContext(GameContextTags);
				if (!GameContextTimeOfDayManager.IsNull())
				{
					TimeOfDayManagerClass = LoadTimeOfDayManagerClass(GameContextTimeOfDayManager);
				}
			}
		}
	}

	if (!TimeOfDayManagerClass.GetDefaultObject())
	{
		TimeOfDayManagerClass = LoadTimeOfDayManagerClass(MissionTimeOfDayManager);
		if (!TimeOfDayManagerClass.GetDefaultObject())
		{
			TimeOfDayManagerClass = LoadTimeOfDayManagerClass(ZoneThemeTimeOfDayManager);
			if (!TimeOfDayManagerClass.GetDefaultObject())
			{
				const FFortWorldSettingsOverride WorldSettingsOverride = WorldSettingsOverrides.FindRef(World->GetFName());
				TimeOfDayManagerClass = LoadTimeOfDayManagerClass(WorldSettingsOverride.TimeOfDayManagerClass);
				if (!TimeOfDayManagerClass.GetDefaultObject())
				{
					TimeOfDayManagerClass = LoadTimeOfDayManagerClass(WorldTimeOfDayManager);
					if (!TimeOfDayManagerClass.GetDefaultObject())
					{
						TimeOfDayManagerClass = LoadTimeOfDayManagerClass(DefaultWorldTimeOfDayManager);
					}
				}
			}
		}
	}

	if (!TimeOfDayManagerClass.GetDefaultObject())
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParameters.Owner = this;
	SpawnParameters.ObjectFlags = RF_Transient | RF_DuplicateTransient;

	const FRotator SpawnRotation(0.0f, WorldTimeOfDayManagerRotationZ, 0.0f);
	TimeOfDayManager = World->SpawnActor(TimeOfDayManagerClass, &FVector::ZeroVector, &SpawnRotation, SpawnParameters);

	if (TimeOfDayManager)
	{
#if WITH_EDITOR
		const FTimeOfDayEditorViewSettings DefaultTimeOfDayEditorSettings;
		if (TimeOfDayEditorSettings == DefaultTimeOfDayEditorSettings)
		{
			TimeOfDayEditorSettings = TimeOfDayManager->GetEditorViewSettings();
		}

		TimeOfDayManager->SetVisibleInEditor(bShowTimeOfDayManager);
		TimeOfDayManager->SetEditorViewSettings(TimeOfDayEditorSettings);
		TimeOfDayManager->SetEditorWeatherSettings(TimeOfDayEditorWeatherSettings);
#endif

		OnTimeOfDayManagerChanged.Broadcast(TimeOfDayManager);
	}

	return TimeOfDayManager;
}

void AFortWorldSettings::RespawnTimeOfDayManager()
{
	if (!TimeOfDayManager)
	{
		CreateTimeOfDayManager();
		return;
	}

	if (AActor* TimeOfDayManagerActor = Cast<AActor>(TimeOfDayManager.GetObject()))
	{
		TimeOfDayManagerActor->Destroy();
	}

	TimeOfDayManager = nullptr;
	OnTimeOfDayManagerChanged.Broadcast(TScriptInterface<IFortTimeOfDayManagerInterface>());

	TimeOfDayManager = CreateTimeOfDayManager();
}

TSubclassOf<AInfo> AFortWorldSettings::GetWorldTimeOfDayManagerClass() const
{
	return LoadTimeOfDayManagerClass(WorldTimeOfDayManager);
}

#if WITH_EDITOR
void AFortWorldSettings::UpdateTimeOfDayManagerHiddenEditorViews()
{
	if (TimeOfDayManager)
	{
		TimeOfDayManager->UpdateHiddenEditorViews();
	}
}
#endif

void AFortWorldSettings::UpdateWorldSettingsOverrides(bool bRespawnTimeOfDayManager)
{
	WorldSettingsOverrides.Empty();

	if (OverrideDataTable)
	{
		if (ensure(OverrideDataTable->RowStruct == FFortWorldSettingsOverride::StaticStruct()))
		{
			for (const TPair<FName, uint8*>& RowPair : OverrideDataTable->GetRowMap())
			{
				const FFortWorldSettingsOverride* WorldSettingsOverride = reinterpret_cast<const FFortWorldSettingsOverride*>(RowPair.Value);
				if (!WorldSettingsOverride->World.IsNull())
				{
					WorldSettingsOverrides.Add(FName(FStringView(WorldSettingsOverride->World.GetLongPackageName())), *WorldSettingsOverride);
				}
			}
		}
	}

	if (bRespawnTimeOfDayManager)
	{
		RespawnTimeOfDayManager();
	}
}

void AFortWorldSettings::HandlePostWorldInitialization(UWorld* World, const UWorld::InitializationValues IVS)
{
	if (World == GetWorld())
	{
		ensure(World != nullptr);
		ensure(World == nullptr || !World->IsGameWorld());

		CreateTimeOfDayManager();
		FWorldDelegates::OnPostWorldInitialization.RemoveAll(this);
	}
}

void AFortWorldSettings::CreateLevelOverlayManager()
{
	UWorld* World = GetWorld();
	if (World && IsInPersistentLevel() && (World->WorldType == EWorldType::Game || World->WorldType == EWorldType::Editor || World->WorldType == EWorldType::PIE) && !LevelOverlayManager)
	{
		if (CVarAllowLevelOverlays.GetValueOnGameThread())
		{
			LevelOverlayManager = NewObject<UFortLevelOverlayManager>(this, TEXT("LevelOverlayManager"), RF_Transient | RF_DuplicateTransient | RF_TextExportTransient);
			LevelOverlayManager->Initialize(World);
		}
	}
}

void AFortWorldSettings::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	CreateTimeOfDayManager();
	CreateLevelOverlayManager();
}

void AFortWorldSettings::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();

	if (IsInPersistentLevel())
	{
		WorldSettingsOverrides.Empty();

		if (OverrideDataTable)
		{
			OverrideDataTable->OnDataTableChanged().RemoveAll(this);
			OverrideDataTable->OnDataTableChanged().AddUObject(this, &AFortWorldSettings::UpdateWorldSettingsOverrides, true);
			UpdateWorldSettingsOverrides(false);
		}
	}
}

void AFortWorldSettings::PostUnregisterAllComponents()
{
	Super::PostUnregisterAllComponents();

	if (OverrideDataTable)
	{
		OverrideDataTable->OnDataTableChanged().RemoveAll(this);
	}
}

void AFortWorldSettings::PostActorCreated()
{
	Super::PostActorCreated();

	if (UWorld* World = GetWorld())
	{
		if (!World->IsGameWorld())
		{
			if (!TimeOfDayManager)
			{
				CreateTimeOfDayManager();
			}

			CreateLevelOverlayManager();

			if (!TimeOfDayManager)
			{
				FWorldDelegates::OnPostWorldInitialization.AddUObject(this, &AFortWorldSettings::HandlePostWorldInitialization);
			}
		}
	}
}

void AFortWorldSettings::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TimeOfDayManager)
	{
		if (AActor* TimeOfDayManagerActor = Cast<AActor>(TimeOfDayManager.GetObject()))
		{
			TimeOfDayManagerActor->Destroy();
		}

		TimeOfDayManager = nullptr;
		OnTimeOfDayManagerChanged.Broadcast(TScriptInterface<IFortTimeOfDayManagerInterface>());
	}

	if (LevelOverlayManager)
	{
		LevelOverlayManager->Deinitialize();
		LevelOverlayManager = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

#if WITH_EDITOR
void AFortWorldSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, WorldTimeOfDayManager))
	{
		if (!TimeOfDayManager || TimeOfDayManager.GetObject()->HasAnyFlags(RF_Transient) || WorldTimeOfDayManager != TSoftClassPtr<AInfo>(TimeOfDayManager.GetObject()->GetClass()))
		{
			RespawnTimeOfDayManager();
		}
	}
	else if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bShowTimeOfDayManager))
	{
		if (TimeOfDayManager)
		{
			TimeOfDayManager->SetVisibleInEditor(bShowTimeOfDayManager);
		}
	}
	else if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bSpawnTimeOfDayManager) || PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bDisableAllTimeOfDayManagers))
	{
		if (TimeOfDayManager)
		{
			RespawnTimeOfDayManager();
		}
	}
	else if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, WorldTimeOfDayManagerRotationZ))
	{
		if (AActor* TimeOfDayManagerActor = Cast<AActor>(TimeOfDayManager.GetObject()))
		{
			TimeOfDayManagerActor->SetActorRotation(FRotator(0.0f, WorldTimeOfDayManagerRotationZ, 0.0f));
		}
	}
	else if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, TimeOfDayEditorWeatherSettings))
	{
		if (TimeOfDayManager)
		{
			TimeOfDayManager->SetEditorWeatherSettings(TimeOfDayEditorWeatherSettings);
		}
	}
	else
	{
		if (TimeOfDayEditorSettings.PostEditChangeProperty(PropertyChangedEvent, GET_MEMBER_NAME_CHECKED(AFortWorldSettings, TimeOfDayEditorSettings), TimeOfDayManager) && TimeOfDayManager)
		{
			TimeOfDayManager->SetEditorViewSettings(TimeOfDayEditorSettings);
		}
	}
}

void AFortWorldSettings::PostEditUndo()
{
	Super::PostEditUndo();

	bool bTimeOfDayManagerClassChanged = false;
	if (TimeOfDayManager)
	{
		UClass* TimeOfDayManagerClass = TimeOfDayManager.GetObject()->GetClass();
		UClass* DesiredTimeOfDayManagerClass = WorldTimeOfDayManager.Get() ? WorldTimeOfDayManager.Get() : DefaultWorldTimeOfDayManager.Get();
		if (DesiredTimeOfDayManagerClass)
		{
			bTimeOfDayManagerClassChanged = TimeOfDayManagerClass != DesiredTimeOfDayManagerClass;
		}
	}

	const bool bShouldHaveTimeOfDayManager = bSpawnTimeOfDayManager && !bDisableAllTimeOfDayManagers;
	if ((TimeOfDayManager.GetInterface() != nullptr) != bShouldHaveTimeOfDayManager || bTimeOfDayManagerClassChanged)
	{
		RespawnTimeOfDayManager();
	}
}
#endif

void AFortWorldSettings::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortWorldSettings, bDisableAllTimeOfDayManagers);
}

bool AFortWorldSettings::BuildHLODActor(const FBuildHLODActorParams& BuildHLODActorParams)
{
	return false;
}
