// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/FortHLODStaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Core/FortSignificanceManager.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FortniteGame.h"
#include "Internationalization/Text.h"
#include "LevelOverlay/FortLevelOverlayManager.h"
#include "Logging/MessageLog.h"
#include "Logging/TokenizedMessage.h"
#include "Materials/MaterialInstance.h"
#include "Misc/PackageName.h"
#include "Misc/UObjectToken.h"
#include "UObject/ObjectSaveContext.h"
#include "UObject/UObjectIterator.h"
#if WITH_EDITOR
#include "FileHelpers.h"
#endif

static const FGuid FortReleaseBranchCustomVersionGuid(0x601D1886, 0xAC644F84, 0xAA16D3DE, 0x0DEAC7D6);

AFortHLODSMActor::AFortHLODSMActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bIsDynamic = false;
	bStartHidden = false;
	HLODIndex = -1;
	MaxDrawDistanceMultiplier = 1.0f;

	USceneComponent* DefaultSceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("DefaultSceneRoot"));
	DefaultSceneRoot->SetMobility(EComponentMobility::Static);
	SetRootComponent(DefaultSceneRoot);
}

FName AFortHLODSMActor::GetActorFName() const
{
	return ActorFName;
}

void AFortHLODSMActor::SetHLODVisibility(bool bVisible)
{
	if (RootComponent)
	{
		RootComponent->SetVisibility(bVisible, USceneComponent::EVisibilityPropagation::Propagate);
	}

	MarkComponentsRenderStateDirty();
}

void AFortHLODSMActor::PreSave(FObjectPreSaveContext ObjectSaveContext)
{
	Super::PreSave(ObjectSaveContext);

	if (ObjectSaveContext.IsCooking())
	{
		if (!StaticMeshComponent && !HLODStaticMesh.ToSoftObjectPath().GetLongPackageFName().IsNone())
		{
			LoadHLODStaticMesh(0.0f);
		}

		if (StaticMeshComponent)
		{
			if (StaticMeshComponent->HasAnyFlags(RF_Transient | RF_DuplicateTransient))
			{
				const EObjectFlags FlagsToClear = RF_Transient | RF_DuplicateTransient;
				StaticMeshComponent->ClearFlags(FlagsToClear);
				ForEachObjectWithOuter(StaticMeshComponent, [FlagsToClear](UObject* SubObject)
				{
					SubObject->ClearFlags(FlagsToClear);
				}, true);
			}
		}
	}
}

void AFortHLODSMActor::PostLoad()
{
	Super::PostLoad();

	if (!HLODStaticMesh.ToSoftObjectPath().GetLongPackageFName().IsNone())
	{
		FTSTicker::GetCoreTicker().AddTicker(FTSTicker::FDelegate::CreateUObject(this, &AFortHLODSMActor::LoadHLODStaticMesh));
	}
}

void AFortHLODSMActor::Serialize(FStructuredArchive::FRecord Record)
{
	FArchiveUObjectFromStructuredArchive Adapter(Record.EnterField(TEXT("BaseClassAutoGen")));
	AFortHLODSMActor::Serialize(Adapter.GetArchive());
	Adapter.Close();
}

void AFortHLODSMActor::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);

	Ar.UsingCustomVersion(FortReleaseBranchCustomVersionGuid);
	if (Ar.CustomVer(FortReleaseBranchCustomVersionGuid) < 4)
	{
		if (StaticMeshComponent)
		{
			StaticMeshComponent->LDMaxDrawDistance = 0.0f;
			StaticMeshComponent->bNeverDistanceCull = true;
		}
	}
}

bool AFortHLODSMActor::NeedsLoadForServer() const
{
	return false;
}

void AFortHLODSMActor::BeginPlay()
{
	Super::BeginPlay();

	if (bStartHidden)
	{
		SetHLODVisibility(false);
	}

	UWorld* World = GetWorld();
	if (UFortSignificanceManager* SignificanceManager = USignificanceManager::Get<UFortSignificanceManager>(World))
	{
		SignificanceManager->AddHLODActor(this);
	}

	if (!OverlayLevelName.IsNone())
	{
		if (UFortLevelOverlayManager* LevelOverlayManager = UFortLevelOverlayManager::Get(World))
		{
			LevelOverlayManager->RegisterHLODActor(this);
		}
	}
}

void AFortHLODSMActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UWorld* World = GetWorld();
	if (UFortSignificanceManager* SignificanceManager = USignificanceManager::Get<UFortSignificanceManager>(World))
	{
		SignificanceManager->RemoveHLODActor(this);
	}

	if (!OverlayLevelName.IsNone())
	{
		if (UFortLevelOverlayManager* LevelOverlayManager = UFortLevelOverlayManager::Get(World))
		{
			LevelOverlayManager->UnregisterHLODActor(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AFortHLODSMActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	SetHLODVisibility(UFortSignificanceManager::AreHLODsVisible());
}

void AFortHLODSMActor::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();

#if WITH_EDITOR
	if (StaticMeshComponent)
	{
		if (UMaterialInstance* MaterialInstance = Cast<UMaterialInstance>(StaticMeshComponent->GetMaterial(0)))
		{
			if (!MaterialInstance->BasePropertyOverrides.DitheredLODTransition && MaterialInstance->GetBlendMode() != BLEND_Translucent)
			{
				FFormatNamedArguments Arguments;
				Arguments.Add(TEXT("MaterialName"), FText::FromString(MaterialInstance->GetName()));

				FMessageLog MessageLog("MapCheck");
				MessageLog.Warning()
					->AddToken(FUObjectToken::Create(MaterialInstance))
					->AddToken(FTextToken::Create(FText::Format(NSLOCTEXT("AFortHLODSMActor", "AFortHLODSMActor_PostRegisterAllComponents", "HLOD Material {MaterialName} is not a Dithering Material."), Arguments)))
					->AddToken(FActionToken::Create(
						NSLOCTEXT("AFortHLODSMActor", "AFortHLODSMActor_PostRegisterAllComponents_MakeDithering", "Make Dithering Material"),
						NSLOCTEXT("AFortHLODSMActor", "AFortHLODSMActor_PostRegisterAllComponents_MakeDitheringDesc", "Changes the Material to be Dithering."),
						FOnActionTokenExecuted::CreateUObject(this, &AFortHLODSMActor::MakeMaterialDithering, MaterialInstance),
						true));
				FMessageLog("MapCheck").Open(EMessageSeverity::Warning);
			}
		}
	}
#endif
}

bool AFortHLODSMActor::LoadHLODStaticMesh(float DeltaTime)
{
	if (!StaticMeshComponent)
	{
		const FString HLODMeshPackageName = HLODStaticMesh.ToSoftObjectPath().GetLongPackageName();
		if (FPackageName::IsValidLongPackageName(HLODMeshPackageName, true))
		{
			UStaticMesh* LoadedStaticMesh = Cast<UStaticMesh>(HLODStaticMesh.LoadSynchronous());
			if (LoadedStaticMesh)
			{
				SetHLODStaticMesh(LoadedStaticMesh);
			}
			else
			{
				UE_LOG(LogFort, Warning, TEXT("Out of date HLOD streaming data - Couldn't load static mesh '%s'. Please rebuild streaming data for '%s'"), *HLODStaticMesh.ToString(), *GetWorld()->GetName());

				FFormatNamedArguments Arguments;
				Arguments.Add(TEXT("StaticMeshAsset"), FText::FromString(HLODStaticMesh.ToString()));
				Arguments.Add(TEXT("MapName"), FText::FromString(GetWorld()->GetName()));

				FMessageLog MessageLog("HLODResults");
				MessageLog.Warning()
					->AddToken(FUObjectToken::Create(this))
					->AddToken(FTextToken::Create(FText::Format(NSLOCTEXT("AFortHLODSMActor", "HLODError_MeshNotFound", "Out of date HLOD streaming data - Couldn't load static mesh '{StaticMeshAsset}'. Please rebuild streaming data for '{MapName}'."), Arguments)));
				MessageLog.Open(EMessageSeverity::Info);
			}
		}
		else
		{
			UE_LOG(LogFort, Display, TEXT("Skipping loading HLOD mesh '%s' in '%s'. The mesh is in a disabled plugin or has an invalid path."), *HLODStaticMesh.ToString(), *GetWorld()->GetName());
		}
	}

	return false;
}

void AFortHLODSMActor::SetHLODStaticMesh(UStaticMesh* StaticMesh)
{
	if (!ensure(StaticMeshComponent == nullptr))
	{
		return;
	}

	bool bMarkPackageDirty = GetOutermost()->HasAnyPackageFlags(PKG_NewlyCreated);
	if (StaticMesh && HLODStaticMesh.ToSoftObjectPath() != FSoftObjectPath(StaticMesh))
	{
		bMarkPackageDirty = true;
	}

	HLODStaticMesh = StaticMesh;

	StaticMeshComponent = NewObject<UStaticMeshComponent>(this, TEXT("StaticMeshComponent"), RF_Transient | RF_DuplicateTransient);
	StaticMeshComponent->SetStaticMesh(HLODStaticMesh.Get());

	ConfigureStaticMeshComponent(StaticMeshComponent);

	if (!bMarkPackageDirty)
	{
		GetOutermost()->SetDirtyFlag(false);
	}
}

void AFortHLODSMActor::ConfigureStaticMeshComponent(UStaticMeshComponent* Component)
{
	if (Component)
	{
		Component->SetupAttachment(RootComponent);
		Component->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName, true);
		Component->Mobility = EComponentMobility::Static;
		Component->SetGenerateOverlapEvents(false);
		Component->CastShadow = false;
		Component->bCastDynamicShadow = false;
		Component->bCastStaticShadow = false;
		Component->bAllowCullDistanceVolume = false;
		Component->bNeverDistanceCull = true;
		Component->MinDrawDistance = 0.001f;
		Component->RegisterComponent();
		AddInstanceComponent(Component);
	}
}

#if WITH_EDITOR
void AFortHLODSMActor::MakeMaterialDithering(UMaterialInstance* MaterialInstance)
{
	if (MaterialInstance)
	{
		MaterialInstance->MarkPackageDirty();
		MaterialInstance->BasePropertyOverrides.bOverride_DitheredLODTransition = true;
		MaterialInstance->BasePropertyOverrides.DitheredLODTransition = true;
		MaterialInstance->PostEditChange();
		FlushRenderingCommands();

		TArray<UPackage*> PackagesToSave;
		PackagesToSave.Add(MaterialInstance->GetOutermost());
		FEditorFileUtils::PromptForCheckoutAndSave(PackagesToSave, true, true, nullptr, false, true);
	}
}
#endif
