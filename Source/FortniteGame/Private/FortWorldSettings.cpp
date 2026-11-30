// Copyright Epic Games, Inc. All Rights Reserved.

#include "FortWorldSettings.h"
#include "Building/BuildingActor.h"
#include "Engine/Engine.h"
#include "Engine/Level.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "Environment/FortProceduralFoliageComponent.h"
#include "FortGlobals.h"
#include "FortStaticMeshActor.h"
#include "InstancedFoliageActor.h"
#include "LevelSaveSpawnableInterface.h"
#include "Minigame/FortMinigameSettingsBuilding.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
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

float AFortWorldSettings::GetCullDistanceForObjectSize(const AFortWorldSettings* WorldSettings, float ObjectSize)
{
	float MinObjectSize;
	float MinDistance;
	float MaxObjectSize;
	float MaxDistance;
	if (WorldSettings != nullptr)
	{
		MinObjectSize = WorldSettings->MinCullObjectSize;
		MaxObjectSize = WorldSettings->MaxCullObjectSize;
		MinDistance = WorldSettings->MinCullDistance;
		MaxDistance = WorldSettings->MaxCullDistance;
	}
	else
	{
		const UFortGlobals* FortGlobals = GetDefault<UFortGlobals>();
		MinObjectSize = FortGlobals->MinCullObjectSize;
		MaxObjectSize = FortGlobals->MaxCullObjectSize;
		MinDistance = FortGlobals->MinCullDistance;
		MaxDistance = FortGlobals->MaxCullDistance;
	}

	const float ClampedSize = FMath::Max(FMath::Min(MaxObjectSize, ObjectSize), MinObjectSize);
	const float Alpha = (ClampedSize - MinObjectSize) / (MaxObjectSize - MinObjectSize);
	return (logf((Alpha * 9.0f) + 1.0f) * 0.43429446f) * (MaxDistance - MinDistance) + MinDistance;
}

#if WITH_EDITOR
static void UpdateStaticMeshActorCullDistance(AFortStaticMeshActor* StaticMeshActor)
{
	UStaticMeshComponent* StaticMeshComponent = StaticMeshActor->GetStaticMeshComponent();
	if (StaticMeshComponent == nullptr)
	{
		return;
	}

	UWorld* World = StaticMeshActor->GetWorld();
	AFortWorldSettings* WorldSettings = World != nullptr ? Cast<AFortWorldSettings>(World->GetWorldSettings(false, true)) : nullptr;
	const UWorldPartitionRuntimeCell* RuntimeCell = StaticMeshActor->GetLevel()->GetWorldPartitionRuntimeCell();
	const bool bHLODRelevant = StaticMeshActor->IsHLODRelevant();
	const bool bHasLODParent = StaticMeshComponent->GetLODParentPrimitive() != nullptr;

	float CullDistance = 0.0f;
	if (!((RuntimeCell != nullptr && bHLODRelevant) || bHasLODParent))
	{
		CullDistance = StaticMeshComponent->LDMaxDrawDistance;
		if (!(CullDistance > 0.0f))
		{
			CullDistance = AFortWorldSettings::GetCullDistanceForObjectSize(WorldSettings, static_cast<float>(StaticMeshComponent->Bounds.SphereRadius));
		}
	}

	StaticMeshComponent->SetCachedMaxDrawDistance(CullDistance);
}

static bool CanSaveClassToCreativeVolume(UClass* Class)
{
	if (Class == nullptr)
	{
		return false;
	}

	UObject* DefaultObject = Class->GetDefaultObject();
	if (DefaultObject != nullptr && DefaultObject->GetClass()->ImplementsInterface(ULevelSaveSpawnable::StaticClass()))
	{
		return ILevelSaveSpawnable::Execute_CanBeSavedToCreativeVolume(DefaultObject);
	}
	return false;
}

static bool CanSaveClassToPlayset(UClass* Class, EPlaysetCategory Category)
{
	if (Class == nullptr || !Class->IsChildOf(AActor::StaticClass()))
	{
		return false;
	}

	UObject* DefaultObject = Class->GetDefaultObject();
	if (DefaultObject != nullptr
		&& (Category != EPlaysetCategory::Device || DefaultObject->GetClass()->IsChildOf(ABuildingActor::StaticClass()))
		&& DefaultObject->GetClass()->ImplementsInterface(ULevelSaveSpawnable::StaticClass())
		&& (ILevelSaveSpawnable::Execute_CanBeSavedToPlayset(DefaultObject) || (Category == EPlaysetCategory::Island && DefaultObject->GetClass()->IsChildOf(AFortMinigameSettingsBuilding::StaticClass()))))
	{
		return true;
	}
	return false;
}

void AFortWorldSettings::UpdateCullDistances()
{
	for (TActorIterator<ABuildingActor> It(GetWorld()); It; ++It)
	{
		It->UpdateCullDistance(false);
	}

	for (TActorIterator<AFortStaticMeshActor> It(GetWorld()); It; ++It)
	{
		UpdateStaticMeshActorCullDistance(*It);
	}
}

void AFortWorldSettings::UpdateProceduralFoliageComponent()
{
	if (bUseProceduralFoliage)
	{
		if (ProceduralComponent != nullptr)
		{
			return;
		}

		Modify(true);
		ProceduralComponent = NewObject<UFortProceduralFoliageComponent>(this, TEXT("FortProceduralFoliageComponent"));
	}
	else
	{
		if (ProceduralComponent == nullptr)
		{
			return;
		}

		Modify(true);
		ProceduralComponent->DestroyComponent(false);
		ProceduralComponent->SetFlags(RF_Transient);
		ProceduralComponent->Rename(nullptr, GetTransientPackage(), REN_None);
		ProceduralComponent = nullptr;
	}
}

void AFortWorldSettings::UpdateProceduralFoliage(bool bRegenerate)
{
	UWorld* World = GetWorld();
	if (World->WorldType == EWorldType::Inactive)
	{
		return;
	}

	World = GetWorld();
	if (World != nullptr && World->GetWorldPartition() != nullptr)
	{
		return;
	}

	FGuid ProceduralGuid;
	if (ProceduralComponent != nullptr)
	{
		ProceduralGuid = ProceduralComponent->GetProceduralGuid();
	}

	UpdateProceduralFoliageComponent();

	if (ProceduralComponent == nullptr && ProceduralGuid.IsValid())
	{
		for (TActorIterator<AInstancedFoliageActor> It(GetWorld()); It; ++It)
		{
			It->ForEachFoliageInfo([&ProceduralGuid](UFoliageType* FoliageType, FFoliageInfo& FoliageInfo)
			{
				TArray<int32> InstancesToRemove;
				for (int32 InstanceIndex = 0; InstanceIndex < FoliageInfo.Instances.Num(); ++InstanceIndex)
				{
					if (FoliageInfo.Instances[InstanceIndex].ProceduralGuid == ProceduralGuid)
					{
						InstancesToRemove.Add(InstanceIndex);
					}
				}
				if (InstancesToRemove.Num() > 0)
				{
					FoliageInfo.RemoveInstances(InstancesToRemove, true);
				}
				return true;
			});
		}
	}
}

void AFortWorldSettings::UpdatePlaysetBoundingBox(FPlaysetSettings& InPlaysetSettings)
{
	UWorld* World = GetWorld();
	ensure(World != nullptr);
	ULevel* Level = World != nullptr ? World->PersistentLevel.Get() : nullptr;
	if (ensure(Level != nullptr))
	{
		FBox Bounds(ForceInit);
		for (AActor* Actor : Level->Actors)
		{
			if (Actor == nullptr)
			{
				continue;
			}

			UClass* ActorClass = Actor->GetClass();
			if (CanSaveClassToCreativeVolume(ActorClass) && CanSaveClassToPlayset(ActorClass, InPlaysetSettings.Category))
			{
				Bounds += Actor->GetComponentsBoundingBox(true, false);
			}
		}

		const float SizeX = static_cast<float>((Bounds.Max.X - Bounds.Min.X) * 0.001953125);
		const float SizeY = static_cast<float>((Bounds.Max.Y - Bounds.Min.Y) * 0.001953125);
		const double SizeZ = (Bounds.Max.Z - Bounds.Min.Z) * 0.002604166666666667;

		const int32 CellsX = static_cast<int32>(FMath::CeilToFloat(SizeX));
		const int32 CellsY = static_cast<int32>(FMath::CeilToFloat(SizeY));
		const int32 CellsZ = static_cast<int32>(FMath::CeilToDouble(SizeZ));

		InPlaysetSettings.BoundingBox.X = CellsX + ((CellsX & 1) == 0 ? 1 : 0);
		InPlaysetSettings.BoundingBox.Y = CellsY + ((CellsY & 1) == 0 ? 1 : 0);
		InPlaysetSettings.BoundingBox.Z = CellsZ > 1 ? CellsZ : 1;
	}
}

void AFortWorldSettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyChangedEvent.Property != nullptr)
	{
		if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, MinCullObjectSize)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, MinCullDistance)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, MaxCullObjectSize)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, MaxCullDistance)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bUseWorldSpecificCullDistanceOverride))
		{
			UpdateCullDistances();
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property == nullptr)
	{
		return;
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bUseProceduralFoliage))
	{
		UpdateProceduralFoliage(false);
		return;
	}

	if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, WorldTimeOfDayManager))
	{
		bool bRespawn = true;
		if (TimeOfDayManager.GetObject() != nullptr && TimeOfDayManager.GetInterface() != nullptr)
		{
			if (!TimeOfDayManager.GetObject()->HasAnyFlags(RF_Transient))
			{
				bRespawn = WorldTimeOfDayManager != TSoftClassPtr<AInfo>(TimeOfDayManager.GetObject()->GetClass());
			}
		}
		if (bRespawn)
		{
			RespawnTimeOfDayManager();
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bShowTimeOfDayManager))
	{
		if (TimeOfDayManager.GetObject() != nullptr && TimeOfDayManager.GetInterface() != nullptr)
		{
			TimeOfDayManager->SetVisibleInEditor(bShowTimeOfDayManager);
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bSpawnTimeOfDayManager) || PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bDisableAllTimeOfDayManagers))
	{
		if (TimeOfDayManager.GetObject() != nullptr && TimeOfDayManager.GetInterface() != nullptr)
		{
			RespawnTimeOfDayManager();
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, WorldTimeOfDayManagerRotationZ))
	{
		if (AActor* TimeOfDayManagerActor = Cast<AActor>(TimeOfDayManager.GetObject()))
		{
			TimeOfDayManagerActor->SetActorRotation(FRotator(0.0f, WorldTimeOfDayManagerRotationZ, 0.0f), ETeleportType::None);
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, bResetPlaysetPropSettings))
	{
		PlaysetPropSettingsByClass.Empty();
		bResetPlaysetPropSettings = false;
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(FPlaysetSettings, bAutomaticBoundingBox))
	{
		if (!PlaysetSettings.bAutomaticBoundingBox)
		{
			UpdatePlaysetBoundingBox(PlaysetSettings);
		}
	}
	else if (PropertyChangedEvent.GetMemberPropertyName() == GET_MEMBER_NAME_CHECKED(AFortWorldSettings, TimeOfDayEditorWeatherSettings))
	{
		if (TimeOfDayManager.GetObject() != nullptr && TimeOfDayManager.GetInterface() != nullptr)
		{
			TimeOfDayManager->SetEditorWeatherSettings(TimeOfDayEditorWeatherSettings);
		}
	}
	else
	{
		if (TimeOfDayEditorSettings.PostEditChangeProperty(PropertyChangedEvent, GET_MEMBER_NAME_CHECKED(AFortWorldSettings, TimeOfDayEditorSettings), TimeOfDayManager) && TimeOfDayManager.GetObject() != nullptr && TimeOfDayManager.GetInterface() != nullptr)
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
