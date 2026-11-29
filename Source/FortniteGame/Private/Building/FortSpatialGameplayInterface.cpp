// Copyright Epic Games, Inc. All Rights Reserved.

#include "Building/FortSpatialGameplayInterface.h"
#include "Building/SpatialGameplay/SpatialGameplayTypes.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/OverlapComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameplayVolume.h"
#include "Playspace.h"
#include "PlayspaceLibrary.h"

IFortSpatialGameplayInterface* IFortSpatialGameplayInterface::FindSpatialGameplayInterfaceWithComponent(AActor* Actor, const TSubclassOf<UActorComponent>& ComponentClass)
{
	if (!IsValid(Actor))
	{
		return nullptr;
	}

	APlayspace* Playspace = nullptr;
	if (AGameplayVolume* GameplayVolume = Cast<AGameplayVolume>(Actor))
	{
		Playspace = GameplayVolume->GetPlayspace();
	}
	else
	{
		Playspace = UPlayspaceLibrary::GetPlayspaceForActor(Actor->GetWorld(), Actor);
	}

	return FindSpatialGameplayInterface(Playspace, [&ComponentClass](IFortSpatialGameplayInterface* SpatialGameplayInterface)
	{
		return SpatialGameplayInterface->GetSpatialGameplayActor()->FindComponentByClass(ComponentClass) != nullptr;
	});
}

IFortSpatialGameplayInterface* IFortSpatialGameplayInterface::FindSpatialGameplayInterface(APlayspace* Playspace, TFunctionRef<bool(IFortSpatialGameplayInterface*)> Predicate)
{
	if (!IsValid(Playspace))
	{
		return nullptr;
	}

	if (AGameplayVolume* BoundGameplayVolume = Playspace->GetBoundGameplayVolume())
	{
		if (IFortSpatialGameplayInterface* SpatialGameplayInterface = Cast<IFortSpatialGameplayInterface>(BoundGameplayVolume))
		{
			if (Predicate(SpatialGameplayInterface))
			{
				return SpatialGameplayInterface;
			}
		}
	}

	if (IFortSpatialGameplayInterface* SpatialGameplayInterface = Cast<IFortSpatialGameplayInterface>(Playspace))
	{
		if (Predicate(SpatialGameplayInterface))
		{
			return SpatialGameplayInterface;
		}
	}

	return FindSpatialGameplayInterface(Cast<APlayspace>(Playspace->GetOwner()), Predicate);
}

void IFortSpatialGameplayInterface::SetCurrentPlayset(UFortPlaysetItemDefinition* NewPlayset)
{
}

const UFortPlaysetItemDefinition* IFortSpatialGameplayInterface::GetCurrentPlayset() const
{
	return nullptr;
}

FVector IFortSpatialGameplayInterface::GetSpatialGameplayAreaExtent() const
{
	return FVector::ZeroVector;
}

bool IFortSpatialGameplayInterface::IsPlayerInSpatialGameplayArea(const APlayerState* PlayerState)
{
	return false;
}

TArray<APlayerState*> IFortSpatialGameplayInterface::GetPlayerStatesInSpatialGameplayArea() const
{
	return TArray<APlayerState*>();
}

bool IFortSpatialGameplayInterface::IsActorRegisteredInSpatialGameplayArea(const AActor* Actor) const
{
	return false;
}

bool IFortSpatialGameplayInterface::IsBoundsInSpatialGameplayArea(const FBoxSphereBounds& Bounds)
{
	return false;
}

bool IFortSpatialGameplayInterface::IsActorInSpatialGameplayArea(const AActor* Actor)
{
	return false;
}

bool IFortSpatialGameplayInterface::IsActorInSpatialGameplayArea(const AActor* Actor, const FBoxSphereBounds& Bounds, const bool bFlag)
{
	return false;
}

bool IFortSpatialGameplayInterface::IsLocationInSpatialGameplayArea(const FVector& Location) const
{
	return false;
}

bool IFortSpatialGameplayInterface::OverlapsSpatialGameplayArea(const FVector& Location, const FCollisionShape& Shape)
{
	UStaticMeshComponent* StaticMesh = GetStaticMesh();
	if (StaticMesh == nullptr)
	{
		return false;
	}

	UOverlapComponent* OverlapComponent = Cast<UOverlapComponent>(StaticMesh);
	if (OverlapComponent == nullptr)
	{
		return false;
	}

	const FVector3f ShapeExtent = Shape.GetExtent();
	const FVector Extent(ShapeExtent.X, ShapeExtent.Y, ShapeExtent.Z);
	const FBoxSphereBounds& AreaBounds = OverlapComponent->Bounds;
	if (AreaBounds.Origin.X - AreaBounds.BoxExtent.X <= Location.X + Extent.X
		&& Location.X - Extent.X <= AreaBounds.Origin.X + AreaBounds.BoxExtent.X
		&& AreaBounds.Origin.Y - AreaBounds.BoxExtent.Y <= Location.Y + Extent.Y
		&& Location.Y - Extent.Y <= AreaBounds.Origin.Y + AreaBounds.BoxExtent.Y
		&& AreaBounds.Origin.Z - AreaBounds.BoxExtent.Z <= Location.Z + Extent.Z
		&& Location.Z - Extent.Z <= AreaBounds.Origin.Z + AreaBounds.BoxExtent.Z)
	{
		return OverlapComponent->OverlapComponent(Location, FQuat::Identity, Shape);
	}

	return false;
}

bool IFortSpatialGameplayInterface::OverlapsSpatialGameplayArea(const UPrimitiveComponent* Component)
{
	if (!IsValid(Component))
	{
		return false;
	}

	UStaticMeshComponent* StaticMesh = GetStaticMesh();
	if (StaticMesh == nullptr)
	{
		return false;
	}

	UOverlapComponent* OverlapComponent = Cast<UOverlapComponent>(StaticMesh);
	if (OverlapComponent == nullptr)
	{
		return false;
	}

	const FBoxSphereBounds& AreaBounds = OverlapComponent->Bounds;
	const FBoxSphereBounds& ComponentBounds = Component->Bounds;
	if (AreaBounds.Origin.X - AreaBounds.BoxExtent.X > ComponentBounds.Origin.X + ComponentBounds.BoxExtent.X
		|| ComponentBounds.Origin.X - ComponentBounds.BoxExtent.X > AreaBounds.Origin.X + AreaBounds.BoxExtent.X
		|| AreaBounds.Origin.Y - AreaBounds.BoxExtent.Y > ComponentBounds.Origin.Y + ComponentBounds.BoxExtent.Y
		|| ComponentBounds.Origin.Y - ComponentBounds.BoxExtent.Y > AreaBounds.Origin.Y + AreaBounds.BoxExtent.Y
		|| AreaBounds.Origin.Z - AreaBounds.BoxExtent.Z > ComponentBounds.Origin.Z + ComponentBounds.BoxExtent.Z
		|| ComponentBounds.Origin.Z - ComponentBounds.BoxExtent.Z > AreaBounds.Origin.Z + AreaBounds.BoxExtent.Z)
	{
		return false;
	}

	return OverlapComponent->OverlapComponent(Component->GetComponentLocation(), FQuat::Identity, Component->GetCollisionShape());
}

bool IFortSpatialGameplayInterface::OverlapsSpatialGameplayArea(const AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return false;
	}

	UStaticMeshComponent* StaticMesh = GetStaticMesh();
	if (StaticMesh == nullptr)
	{
		return false;
	}

	UOverlapComponent* OverlapComponent = Cast<UOverlapComponent>(StaticMesh);
	if (OverlapComponent == nullptr)
	{
		return false;
	}

	FVector Origin = FVector::ZeroVector;
	FVector BoxExtent = FVector::ZeroVector;
	Actor->GetActorBounds(true, Origin, BoxExtent, false);

	if (Origin == FVector::ZeroVector)
	{
		const USceneComponent* RootComponent = Actor->GetRootComponent();
		Origin = RootComponent != nullptr ? RootComponent->GetComponentLocation() : FVector::ZeroVector;
	}

	if (BoxExtent == FVector::ZeroVector)
	{
		BoxExtent = FVector::OneVector;
	}

	const FBoxSphereBounds& AreaBounds = OverlapComponent->Bounds;
	if (AreaBounds.Origin.X - AreaBounds.BoxExtent.X > Origin.X + BoxExtent.X
		|| Origin.X - BoxExtent.X > AreaBounds.Origin.X + AreaBounds.BoxExtent.X
		|| AreaBounds.Origin.Y - AreaBounds.BoxExtent.Y > Origin.Y + BoxExtent.Y
		|| Origin.Y - BoxExtent.Y > AreaBounds.Origin.Y + AreaBounds.BoxExtent.Y
		|| AreaBounds.Origin.Z - AreaBounds.BoxExtent.Z > Origin.Z + BoxExtent.Z
		|| Origin.Z - BoxExtent.Z > AreaBounds.Origin.Z + AreaBounds.BoxExtent.Z)
	{
		return false;
	}

	return OverlapComponent->OverlapComponent(Origin, FQuat::Identity, FCollisionShape::MakeBox(FVector3f(BoxExtent)));
}

bool IFortSpatialGameplayInterface::ShouldIgnoreTransientObjectLimits() const
{
	return false;
}

bool IFortSpatialGameplayInterface::IsSavingAllowed() const
{
	return false;
}

void IFortSpatialGameplayInterface::SetSavingAllowed(const bool bAllowSaving)
{
}

bool IFortSpatialGameplayInterface::IsReadOnly() const
{
	return false;
}

void IFortSpatialGameplayInterface::AddActorAtLocation(AActor* Actor, const FVector& Location)
{
}

TArray<AActor*> IFortSpatialGameplayInterface::GetActorsWithinVolumeByClass(TSubclassOf<AActor> ActorClass) const
{
	return TArray<AActor*>();
}

bool IFortSpatialGameplayInterface::GetActorsWithinVolume(TArray<AActor*>& OutActors) const
{
	return false;
}

UStaticMeshComponent* IFortSpatialGameplayInterface::GetStaticMesh() const
{
	return nullptr;
}

void IFortSpatialGameplayInterface::QuerySpatialGameplayData(TFunction<void()> Callback)
{
}

bool IFortSpatialGameplayInterface::HasSpawnPermission(const TObjectPtr<UObject>& Object)
{
	return true;
}

bool IFortSpatialGameplayInterface::IsPickupAllowed(const AActor* Actor)
{
	return true;
}

bool IFortSpatialGameplayInterface::FindPlayerStartTransform(const AController* Controller, FVector& OutLocation, FRotator& OutRotation, bool* bOutFound)
{
	return false;
}

void IFortSpatialGameplayInterface::SetSpatialLoadingStateIfAuthority(ESpatialLoadingState NewState)
{
}

ESpatialLoadingState IFortSpatialGameplayInterface::GetSpatialLoadingState() const
{
	return ESpatialLoadingState();
}

void IFortSpatialGameplayInterface::ClearSpatialGameplayArea(TSharedPtr<FSpatialGameplayClearContext> Context)
{
}

void IFortSpatialGameplayInterface::ReleaseFrozenPlayers()
{
}

void IFortSpatialGameplayInterface::SetSpatialLoadingState(ESpatialLoadingState NewState)
{
}

bool IFortSpatialGameplayInterface::GetSpatialGameplayFlag() const
{
	return false;
}

void IFortSpatialGameplayInterface::SetSpatialGameplayFlag(const bool bFlag)
{
}

EFortVolumeType IFortSpatialGameplayInterface::GetFortVolumeType() const
{
	return EFortVolumeType();
}

ULevel* IFortSpatialGameplayInterface::GetSpatialGameplayLevel() const
{
	return nullptr;
}

void IFortSpatialGameplayInterface::GetSpatialGameplayProjectId(FString& OutProjectId) const
{
}

FString IFortSpatialGameplayInterface::GetSpatialGameplayInterfaceName() const
{
	return FString();
}

FName IFortSpatialGameplayInterface::GetSpatialGameplayInterfaceFName() const
{
	return FName();
}

FName IFortSpatialGameplayInterface::GetSpatialGameplayInterfaceFName()
{
	return static_cast<const IFortSpatialGameplayInterface*>(this)->GetSpatialGameplayInterfaceFName();
}

const AActor* IFortSpatialGameplayInterface::GetSpatialGameplayActor() const
{
	return nullptr;
}

AActor* IFortSpatialGameplayInterface::GetSpatialGameplayActor()
{
	return nullptr;
}

bool IFortSpatialGameplayInterface::IsSpatialGameplayReady() const
{
	return false;
}
