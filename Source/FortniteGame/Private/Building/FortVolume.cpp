// Copyright Epic Games, Inc. All Rights Reserved.

#include "Building/FortVolume.h"
#include "Net/UnrealNetwork.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Building/FortSpatialGameplayInterface.h"
#include "Athena/FortPickupAthena.h"
#include "Building/BuildingActor.h"
#include "Building/BuildingSMActor.h"
#include "Building/FortVolumeManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/OverlapComponent.h"
#include "Creative/CreativeBlueprintLibrary.h"
#include "Creative/CreativeMoveToolOverrides.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "FortLevelSaveComponent.h"
#include "GameFramework/Info.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Pawns/FortPlayerPawn.h"
#include "Player/FortPlayerController.h"
#include "Player/FortPlayerState.h"
#include "PlaysetLevelStreamComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogFortVolume, Log, All);

static TAutoConsoleVariable<bool> CVarEnableBuildingCountStats(TEXT("FortVolume.EnableBuildingCountStats"), true, TEXT("If true, maintain running tallies of building actors that have entered/left the volume"));

static TAutoConsoleVariable<bool> CVarCheckPermissionsOnSpawning(TEXT("FortVolume.CheckPermissionsOnSpawning"), true, TEXT("Whether we check permissions on island spawning on not"));

static TAutoConsoleVariable<bool> CVarShouldFilterActorSpawningByLocation(TEXT("FortVolume.ShouldFilterActorSpawningByLocation"), true, TEXT("When enabled this will avoid spawning actors that are outside of the Volume"));

static FBoxSphereBounds GetPawnBounds(const AActor* Actor)
{
	if (Actor == nullptr)
	{
		ensure(false);
		return FBoxSphereBounds(ForceInit);
	}

	if (UCapsuleComponent* CapsuleComponent = Actor->FindComponentByClass<UCapsuleComponent>())
	{
		return CapsuleComponent->CalcBounds(CapsuleComponent->GetComponentTransform());
	}

	return FBoxSphereBounds(Actor->GetComponentsBoundingBox(false, false));
}

void AFortVolume::AddActor(AActor* ActorToAdd)
{
}

void AFortVolume::AddOrRemovePawnAfterVehicleChange(AFortPlayerPawn* FortPawn, AActor* NewVehicle, AActor* OldVehicle)
{
}

void AFortVolume::AddSelfToVolumeManager()
{
}

void AFortVolume::DestroyVolume()
{
}

FString AFortVolume::GetAccountIdOwnerOfIsland() const
{
	return FString();
}

TArray<AActor*> AFortVolume::GetActorsWithinVolumeByClass(TSubclassOf<AActor> ActorClass) const
{
	TArray<AActor*> Result;
	for (const FObjectKey& ObjectKey : ActorsInVolume)
	{
		UObject* Object = ObjectKey.ResolveObjectPtr();
		if (Object != nullptr && Object->IsA<AActor>())
		{
			UClass* FilterClass = ActorClass.Get();
			if (FilterClass == nullptr || !FilterClass->IsChildOf(AActor::StaticClass()) || Object->GetClass()->IsChildOf(FilterClass))
			{
				Result.Add(CastChecked<AActor>(Object));
			}
		}
	}

	return Result;
}

const UFortPlaysetItemDefinition* AFortVolume::GetCurrentPlayset() const
{
	return CurrentPlayset;
}

UFortVolumePersistenceOptions* AFortVolume::GetFortVolumePersistenceOptions() const
{
	return nullptr;
}

EFortVolumeType AFortVolume::GetFortVolumeType() const
{
	UFortLevelSaveComponent* LevelSaveComponent = nullptr;
	if (IFortSpatialGameplayInterface* SpatialGameplayInterface = IFortSpatialGameplayInterface::FindSpatialGameplayInterfaceWithComponent(const_cast<AFortVolume*>(this), UFortLevelSaveComponent::StaticClass()))
	{
		if (SpatialGameplayInterface->IsSavingAllowed())
		{
			return EFortVolumeType::Island;
		}

		if (AActor* SpatialGameplayActor = SpatialGameplayInterface->GetSpatialGameplayActor())
		{
			LevelSaveComponent = SpatialGameplayActor->FindComponentByClass<UFortLevelSaveComponent>();
		}
	}

	if (LevelSaveComponent == nullptr)
	{
		LevelSaveComponent = FindComponentByClass<UFortLevelSaveComponent>();
	}

	if (LevelSaveComponent != nullptr && !LevelSaveComponent->bCuratedHub)
	{
		return LevelSaveComponent->bCurated ? EFortVolumeType::Featured : EFortVolumeType::Published;
	}

	return EFortVolumeType::Hub;
}

AFortMinigame* AFortVolume::GetMinigame() const
{
	return nullptr;
}

int32 AFortVolume::GetNumPlayersInVolume() const
{
	return int32();
}

UFortVolumeObjectTrackingComponent* AFortVolume::GetObjectTrackingComponent() const
{
	return nullptr;
}

UStaticMeshComponent* AFortVolume::GetStaticMesh() const
{
	return BoundsComponent;
}

bool AFortVolume::GetUserGeneratedContentRestricted() const
{
	return false;
}

bool AFortVolume::HasVolumeBoundsBlocked() const
{
	return false;
}

bool AFortVolume::IsPlayerAllowedInVolume(AFortPlayerController* NewUser)
{
	return false;
}

bool AFortVolume::IsReadOnly() const
{
	return VolumeState == ESpatialLoadingState::ReadOnly || bNeverAllowSaving;
}

bool AFortVolume::IsReady() const
{
	return false;
}

void AFortVolume::OnRep_CurrentPlayset()
{
}

void AFortVolume::OnRep_ObjectTrackingComponent()
{
}

void AFortVolume::OnRep_UserGeneratedContentRestrictions()
{
}

void AFortVolume::OnRep_VolumeState()
{
}

void AFortVolume::RemoveActorWhenDied(AActor* DamagedActor, float Damage, AController* InstigatedBy, AActor* DamageCauser, FVector HitLocation, UPrimitiveComponent* FHitComponent, FName BoneName, FVector Momentum)
{
}

void AFortVolume::RemoveActorWhenEndPlay(AActor* Actor, const EEndPlayReason::Type EndPlayReason)
{
}

void AFortVolume::RemoveAthenaPawnWhenDied(AFortPlayerPawnAthena* FortPlayerPawnAthena)
{
}

void AFortVolume::ServerClearVolume_Implementation()
{
}

void AFortVolume::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortVolume, ObjectTrackingComponent);
	DOREPLIFETIME(AFortVolume, bNeverAllowSaving);
	DOREPLIFETIME(AFortVolume, CurrentPlayset);
	DOREPLIFETIME(AFortVolume, VolumeState);
	DOREPLIFETIME(AFortVolume, bUserGeneratedContentRestricted);
	DOREPLIFETIME(AFortVolume, IslandResourceManagerComponent);
	DOREPLIFETIME(AFortVolume, FortVolumePersistenceOptions);
}

AFortVolume* AFortVolume::GetVolumeFromSpatialGameplayInterface(IFortSpatialGameplayInterface* SpatialGameplayInterface)
{
	if (SpatialGameplayInterface == nullptr)
	{
		return nullptr;
	}

	return Cast<AFortVolume>(SpatialGameplayInterface->GetSpatialGameplayActor());
}

void AFortVolume::SetCurrentPlayset(UFortPlaysetItemDefinition* NewPlayset)
{
	if (CurrentPlayset != NewPlayset)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortVolume, CurrentPlayset, this);
	}

	bPlaysetStateInitialized = true;
	CurrentPlayset = NewPlayset;
	OnRep_CurrentPlayset();
	OnCurrentPlaysetChanged.Broadcast(CurrentPlayset);
}

FBoxSphereBounds AFortVolume::GetBounds() const
{
	if (GetStaticMesh() != nullptr)
	{
		return GetStaticMesh()->Bounds;
	}

	UE_LOG(LogFortVolume, Error, TEXT("AFortVolume::GetBounds - The static mesh should be initialized for: %s"), *GetName());
	return FBoxSphereBounds(ForceInit);
}

FBox AFortVolume::GetBoundsBox() const
{
	return GetBounds().GetBox();
}

FVector AFortVolume::GetSpatialGameplayAreaExtent() const
{
	return GetBounds().BoxExtent;
}

bool AFortVolume::IsPlayerInSpatialGameplayArea(const APlayerState* PlayerState)
{
	if (AFortVolumeManager* VolumeManager = AFortVolumeManager::GetVolumeManagerForWorldContext(this))
	{
		if (IsValid(VolumeManager))
		{
			return VolumeManager->VolumeContainsUser(PlayerState, this);
		}
	}

	return false;
}

TArray<APlayerState*> AFortVolume::GetPlayerStatesInSpatialGameplayArea() const
{
	TArray<APlayerState*> PlayerStates;
	if (AFortVolumeManager* VolumeManager = AFortVolumeManager::GetVolumeManagerForWorldContext(this))
	{
		if (IsValid(VolumeManager))
		{
			PlayerStates = VolumeManager->GetAllPlayerStatesInVolume(this);
		}
	}

	return PlayerStates;
}

bool AFortVolume::IsActorRegisteredInSpatialGameplayArea(const AActor* Actor) const
{
	return ActorsInVolume.Contains(FObjectKey(Actor));
}

bool AFortVolume::IsBoundsInSpatialGameplayArea(const FBoxSphereBounds& Bounds)
{
	return Contains(Bounds, true);
}

bool AFortVolume::IsActorInSpatialGameplayArea(const AActor* Actor)
{
	return Contains(Actor, true);
}

bool AFortVolume::IsActorInSpatialGameplayArea(const AActor* Actor, const FBoxSphereBounds& Bounds, const bool bFlag)
{
	if (Actor == nullptr)
	{
		return false;
	}

	const bool bHasNoBounds = Bounds.BoxExtent.Size() <= UE_DOUBLE_SMALL_NUMBER && FMath::Abs(Bounds.SphereRadius) <= UE_DOUBLE_SMALL_NUMBER;

	if (IsActorRegisteredInSpatialGameplayArea(Actor))
	{
		return true;
	}

	if (!bHasNoBounds && bFlag)
	{
		return Contains(Bounds, !Actor->IsA<APawn>());
	}

	if (const AFortPlayerController* PlayerController = Cast<const AFortPlayerController>(Actor))
	{
		if (APawn* Pawn = PlayerController->GetPawn())
		{
			return IsActorInSpatialGameplayArea(Pawn, GetPawnBounds(Pawn), bFlag);
		}

		if (AFortVolumeManager* VolumeManager = AFortVolumeManager::GetVolumeManagerForWorldContext(this))
		{
			if (IsValid(VolumeManager))
			{
				if (APlayerState* PlayerState = PlayerController->PlayerState)
				{
					AFortVolume* Volume = nullptr;
					if (IsValid(PlayerState))
					{
						Volume = VolumeManager->GetVolumeForPlayerState(PlayerState);
					}

					return Volume == this;
				}
			}
		}

		return false;
	}

	if (const APlayerState* PlayerState = Cast<const APlayerState>(Actor))
	{
		if (APawn* Pawn = PlayerState->GetPawn())
		{
			return IsActorInSpatialGameplayArea(Pawn, GetPawnBounds(Pawn), bFlag);
		}

		if (AFortVolumeManager* VolumeManager = AFortVolumeManager::GetVolumeManagerForWorldContext(this))
		{
			if (IsValid(VolumeManager))
			{
				if (!IsValid(PlayerState))
				{
					return false;
				}

				return VolumeManager->GetVolumeForPlayerState(PlayerState) == this;
			}
		}

		return false;
	}

	if (Actor->IsA<AInfo>())
	{
		return false;
	}

	const USceneComponent* RootSceneComponent = Actor->GetRootComponent();
	const FVector ActorLocation = RootSceneComponent != nullptr ? RootSceneComponent->GetComponentLocation() : FVector::ZeroVector;
	return IsLocationInSpatialGameplayArea(ActorLocation);
}

bool AFortVolume::IsLocationInSpatialGameplayArea(const FVector& Location) const
{
	if (BoundsShape == EVolumeShape::Box)
	{
		const FBox Box = GetBoundsBox();
		return Location.X >= Box.Min.X && Location.X <= Box.Max.X
			&& Location.Y >= Box.Min.Y && Location.Y <= Box.Max.Y
			&& Location.Z >= Box.Min.Z && Location.Z <= Box.Max.Z;
	}

	if (BoundsShape == EVolumeShape::Sphere)
	{
		const FBoxSphereBounds Bounds = GetBounds();
		const double Radius = Bounds.SphereRadius + UE_KINDA_SMALL_NUMBER;
		return Radius * Radius >= FMath::Square(Bounds.Origin.Y - Location.Y) + FMath::Square(Bounds.Origin.X - Location.X) + FMath::Square(Bounds.Origin.Z - Location.Z);
	}

	return false;
}

bool AFortVolume::Contains(const FBoxSphereBounds& Bounds, bool bPadding)
{
	if (BoundsShape == EVolumeShape::Box)
	{
		FBox VolumeBox = GetBoundsBox();
		if (bPadding)
		{
			VolumeBox = VolumeBox.ExpandBy(175.0);
		}

		const double MinX = Bounds.Origin.X - Bounds.BoxExtent.X;
		const double MaxX = Bounds.Origin.X + Bounds.BoxExtent.X;
		const double MaxY = Bounds.Origin.Y + Bounds.BoxExtent.Y;
		const double MinY = Bounds.Origin.Y - Bounds.BoxExtent.Y;
		const double MaxZ = Bounds.Origin.Z + Bounds.BoxExtent.Z;
		const double MinZ = Bounds.Origin.Z - Bounds.BoxExtent.Z;
		const bool bMinCornerInside = MinX >= VolumeBox.Min.X && MinX <= VolumeBox.Max.X
			&& MinY >= VolumeBox.Min.Y && MinY <= VolumeBox.Max.Y
			&& MinZ >= VolumeBox.Min.Z && MinZ <= VolumeBox.Max.Z;
		const bool bMaxCornerInside = MaxX >= VolumeBox.Min.X && MaxX <= VolumeBox.Max.X
			&& MaxY >= VolumeBox.Min.Y && MaxY <= VolumeBox.Max.Y
			&& MaxZ >= VolumeBox.Min.Z && MaxZ <= VolumeBox.Max.Z;
		if (bMinCornerInside && bMaxCornerInside)
		{
			return true;
		}
	}
	else if (BoundsShape == EVolumeShape::Sphere)
	{
		const FBoxSphereBounds VolumeBounds = GetBounds();
		const double VolumeRadius = VolumeBounds.SphereRadius + UE_KINDA_SMALL_NUMBER;
		if (Bounds.SphereRadius <= VolumeRadius)
		{
			return (VolumeRadius - Bounds.SphereRadius) * (VolumeRadius - Bounds.SphereRadius) >= FMath::Square(Bounds.Origin.Y - VolumeBounds.Origin.Y) + FMath::Square(Bounds.Origin.X - VolumeBounds.Origin.X) + FMath::Square(Bounds.Origin.Z - VolumeBounds.Origin.Z);
		}
	}

	return false;
}

bool AFortVolume::Contains(const AActor* Actor, bool bFlag)
{
	if (Actor == nullptr)
	{
		return false;
	}

	FBoxSphereBounds ActorBounds(ForceInit);
	UClass* ActorClass = Actor->GetClass();
	if (ActorClass != nullptr)
	{
		if (ActorClass->ImplementsInterface(UCreativeMoveToolOverrides::StaticClass()))
		{
			FVector Offset = FVector::ZeroVector;
			UStaticMesh* CollisionStaticMesh = ICreativeMoveToolOverrides::Execute_GetCollisionStaticMesh(Actor, Offset);
			if (CollisionStaticMesh == nullptr || !IsValid(CollisionStaticMesh))
			{
				UE_LOG(LogFortVolume, Verbose, TEXT("AFortVolume::Contains   %s -- Implements UCreativeMoveToolOverrides but did not provide a valid Box: "), *Actor->GetName());
				return IsActorInSpatialGameplayArea(Actor, ActorBounds, bFlag);
			}

			ActorBounds = CollisionStaticMesh->GetBounds();
			ActorBounds.Origin += Offset;
			ActorBounds = ActorBounds.TransformBy(Actor->GetActorTransform());
			return IsActorInSpatialGameplayArea(Actor, ActorBounds, bFlag);
		}
	}

	if (const ABuildingSMActor* BuildingSMActor = Cast<const ABuildingSMActor>(Actor))
	{
		if (UStaticMeshComponent* BuildingMeshComponent = BuildingSMActor->GetBuildingMeshComponent())
		{
			ActorBounds = BuildingMeshComponent->Bounds;
		}
		else
		{
			ActorBounds = FBoxSphereBounds(Actor->GetComponentsBoundingBox(false, false));
		}
	}
	else if (Actor->IsA<APawn>())
	{
		ActorBounds = GetPawnBounds(Actor);
	}
	else
	{
		ActorBounds = FBoxSphereBounds(Actor->GetComponentsBoundingBox(!Actor->IsA<AInfo>(), false));
	}

	return IsActorInSpatialGameplayArea(Actor, ActorBounds, bFlag);
}

bool AFortVolume::OverlapsSpatialGameplayArea(const FVector& Location, const FCollisionShape& Shape)
{
	return IFortSpatialGameplayInterface::OverlapsSpatialGameplayArea(Location, Shape);
}

bool AFortVolume::OverlapsSpatialGameplayArea(const UPrimitiveComponent* Component)
{
	return IFortSpatialGameplayInterface::OverlapsSpatialGameplayArea(Component);
}

bool AFortVolume::OverlapsSpatialGameplayArea(const AActor* Actor)
{
	return IFortSpatialGameplayInterface::OverlapsSpatialGameplayArea(Actor);
}

bool AFortVolume::ShouldIgnoreTransientObjectLimits() const
{
	return bShouldIgnoreTransientObjectLimits;
}

bool AFortVolume::IsSavingAllowed() const
{
	return !bNeverAllowSaving;
}

void AFortVolume::SetSavingAllowed(const bool bAllowSaving)
{
	if (bNeverAllowSaving != !bAllowSaving)
	{
		bNeverAllowSaving = !bAllowSaving;
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortVolume, bNeverAllowSaving, this);
	}
}

void AFortVolume::AddActorAtLocation(AActor* Actor, const FVector& Location)
{
	if (ActorsInVolume.Contains(FObjectKey(Actor)))
	{
		return;
	}

	if (Actor != nullptr && Actor->IsA<APawn>())
	{
		if (AFortPlayerState* FortPlayerState = Cast<AFortPlayerState>(CastChecked<APawn>(Actor)->GetPlayerState()))
		{
			if (!FortPlayerState->GetUniqueId().IsValid())
			{
				return;
			}
		}
	}

	if (!IsActorWithinVolumeBounds(Actor))
	{
		UE_LOG(LogFortVolume, Warning, TEXT("FortVolume::AddActorAtLocation - Removed actor (%s) that wasn't inside this volume %s"), *Actor->GetName(), *GetName());
		return;
	}

	if (GetLocalRole() != ROLE_Authority)
	{
		return;
	}

	bool bAlreadyInSet = false;
	ActorsInVolume.Add(FObjectKey(Actor), &bAlreadyInSet);

	APawn* InstigatorPawn = nullptr;
	if (Actor != nullptr && Actor->IsA<APawn>())
	{
		InstigatorPawn = CastChecked<APawn>(Actor);
	}

	OnActorEnter.Broadcast(Actor, Actor->GetRootComponent(), InstigatorPawn, this);

	UCreativeBlueprintLibrary::HandleActorEnteredContainer(Actor, Actor->GetRootComponent(), InstigatorPawn, this);

	OnActorEnterAtLocation.Broadcast(Actor, Location);

	if (CVarEnableBuildingCountStats.GetValueOnAnyThread() && !bAlreadyInSet && Actor != nullptr)
	{
		if (const ABuildingActor* BuildingActor = Cast<ABuildingActor>(Actor))
		{
			++ActorStats.BuildingTypeCounts.FindOrAdd(BuildingActor->BuildingType);
		}
	}
}

bool AFortVolume::IsActorWithinVolumeBounds(AActor* Actor)
{
	if (!CVarShouldFilterActorSpawningByLocation.GetValueOnAnyThread())
	{
		return true;
	}

	if (Actor == nullptr)
	{
		return true;
	}

	if (!Actor->IsA<ABuildingActor>())
	{
		return true;
	}

	const FBox ActorBox = Actor->GetComponentsBoundingBox(true, false);
	const FBoxSphereBounds VolumeBounds = GetBounds();
	return VolumeBounds.Origin.X - VolumeBounds.BoxExtent.X <= ActorBox.Max.X
		&& ActorBox.Min.X <= VolumeBounds.Origin.X + VolumeBounds.BoxExtent.X
		&& VolumeBounds.Origin.Y - VolumeBounds.BoxExtent.Y <= ActorBox.Max.Y
		&& ActorBox.Min.Y <= VolumeBounds.Origin.Y + VolumeBounds.BoxExtent.Y
		&& VolumeBounds.Origin.Z - VolumeBounds.BoxExtent.Z <= ActorBox.Max.Z
		&& ActorBox.Min.Z <= VolumeBounds.Origin.Z + VolumeBounds.BoxExtent.Z;
}

bool AFortVolume::GetActorsWithinVolume(TArray<AActor*>& OutActors) const
{
	OutActors.Reset(ActorsInVolume.Num());

	TArray<AActor*> PawnActors;
	TArray<AActor*> OtherActors;
	for (const FObjectKey& ObjectKey : ActorsInVolume)
	{
		UObject* Object = ObjectKey.ResolveObjectPtr();
		if (Object != nullptr && Object->IsA<AActor>())
		{
			if (Object->IsA<APawn>())
			{
				PawnActors.Add(CastChecked<AActor>(Object));
			}
			else
			{
				OtherActors.Add(CastChecked<AActor>(Object));
			}
		}
	}

	OutActors.Append(PawnActors);
	OutActors.Append(OtherActors);
	return OutActors.Num() > 0;
}

void AFortVolume::QuerySpatialGameplayData(TFunction<void()> Callback)
{
}

bool AFortVolume::HasSpawnPermission(const TObjectPtr<UObject>& Object)
{
	if (Object == nullptr)
	{
		return false;
	}

	UObject* ResolvedObject = Object;
	if (!ResolvedObject->IsA<AActor>())
	{
		return false;
	}

	if (!CVarCheckPermissionsOnSpawning.GetValueOnAnyThread())
	{
		return true;
	}

	return true;
}

bool AFortVolume::IsPickupAllowed(const AActor* Actor)
{
	if (Actor == nullptr)
	{
		return false;
	}

	if (const AFortPickupAthena* Pickup = Cast<const AFortPickupAthena>(Actor))
	{
		return Pickup->IsValidPickup(nullptr);
	}

	return false;
}

bool AFortVolume::FindPlayerStartTransform(const AController* Controller, FVector& OutLocation, FRotator& OutRotation, bool* bOutFound)
{
	return IFortSpatialGameplayInterface::FindPlayerStartTransform(Controller, OutLocation, OutRotation, bOutFound);
}

void AFortVolume::SetSpatialLoadingStateIfAuthority(ESpatialLoadingState NewState)
{
	if (GetLocalRole() == ROLE_Authority)
	{
		SetSpatialLoadingState(NewState);
	}
}

ESpatialLoadingState AFortVolume::GetSpatialLoadingState() const
{
	return VolumeState;
}

void AFortVolume::ClearSpatialGameplayArea(TSharedPtr<FSpatialGameplayClearContext> Context)
{
	if (GetLocalRole() == ROLE_Authority)
	{
		if (UWorld* World = GetWorld())
		{
			for (FConstPlayerControllerIterator Iterator = World->GetPlayerControllerIterator(); Iterator; ++Iterator)
			{
				const APlayerController* PlayerController = Iterator->Get();
				if (PlayerController != nullptr && PlayerController->PlayerState != nullptr)
				{
					if (AFortPlayerState* FortPlayerState = Cast<AFortPlayerState>(PlayerController->PlayerState))
					{
						if (IsValid(FortPlayerState))
						{
							AFortPlayerPawn* CurrentPawn = FortPlayerState->GetCurrentPawn();
							if (CurrentPawn != nullptr && IsValid(CurrentPawn) && IsActorInSpatialGameplayArea(CurrentPawn))
							{
								FrozenPlayerStates.Add(FortPlayerState);
							}
						}
					}
				}
			}
		}
	}
}

void AFortVolume::ReleaseFrozenPlayers()
{
	if (GetLocalRole() == ROLE_Authority)
	{
		FrozenPlayerStates.Reset();
	}
}

void AFortVolume::SetSpatialLoadingState(ESpatialLoadingState NewState)
{
	if (VolumeState != NewState)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortVolume, VolumeState, this);
	}

	VolumeState = NewState;
	if (NewState == ESpatialLoadingState::Ready)
	{
		ReleaseFrozenPlayers();
	}

	OnRep_VolumeState();
}

bool AFortVolume::GetSpatialGameplayFlag() const
{
	return bSpatialGameplayFlag;
}

void AFortVolume::SetSpatialGameplayFlag(const bool bFlag)
{
	bSpatialGameplayFlag = bFlag;
}

ULevel* AFortVolume::GetSpatialGameplayLevel() const
{
	if (UPlaysetLevelStreamComponent* PlaysetLevelStreamComponent = FindComponentByClass<UPlaysetLevelStreamComponent>())
	{
		return PlaysetLevelStreamComponent->GetLoadedLevel();
	}

	return nullptr;
}

void AFortVolume::GetSpatialGameplayProjectId(FString& OutProjectId) const
{
	if (UFortLevelSaveComponent* LevelSaveComponent = FindComponentByClass<UFortLevelSaveComponent>())
	{
		LevelSaveComponent->GetProjectID(OutProjectId);
	}
}

FString AFortVolume::GetSpatialGameplayInterfaceName() const
{
	return GetName();
}

FName AFortVolume::GetSpatialGameplayInterfaceFName() const
{
	return GetFName();
}

const AActor* AFortVolume::GetSpatialGameplayActor() const
{
	return this;
}

AActor* AFortVolume::GetSpatialGameplayActor()
{
	return this;
}

bool AFortVolume::IsSpatialGameplayReady() const
{
	return VolumeState == ESpatialLoadingState::Ready;
}
