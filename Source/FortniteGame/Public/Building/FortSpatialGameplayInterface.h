// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CollisionShape.h"
#include "Templates/SharedPointer.h"
#include "FortSpatialGameplayInterface.generated.h"

class AActor;
class AController;
class APlayerState;
class APlayspace;
class UActorComponent;
class UFortPlaysetItemDefinition;
class ULevel;
class UObject;
class UPrimitiveComponent;
class UStaticMeshComponent;
enum class EFortVolumeType : uint8;
enum class ESpatialLoadingState : uint8;
struct FSpatialGameplayClearContext;

UINTERFACE(MinimalAPI, BlueprintType, Blueprintable)
class UFortSpatialGameplayInterface : public UInterface
{
	GENERATED_BODY()
};

class FORTNITEGAME_API IFortSpatialGameplayInterface
{
	GENERATED_BODY()

public:
	static IFortSpatialGameplayInterface* FindSpatialGameplayInterfaceWithComponent(AActor* Actor, const TSubclassOf<UActorComponent>& ComponentClass);

	static IFortSpatialGameplayInterface* FindSpatialGameplayInterface(APlayspace* Playspace, TFunctionRef<bool(IFortSpatialGameplayInterface*)> Predicate);

	virtual void SetCurrentPlayset(UFortPlaysetItemDefinition* NewPlayset);

	virtual const UFortPlaysetItemDefinition* GetCurrentPlayset() const;

	virtual FVector GetSpatialGameplayAreaExtent() const;

	virtual bool IsPlayerInSpatialGameplayArea(const APlayerState* PlayerState);

	virtual TArray<APlayerState*> GetPlayerStatesInSpatialGameplayArea() const;

	virtual bool IsActorRegisteredInSpatialGameplayArea(const AActor* Actor) const;

	virtual bool IsBoundsInSpatialGameplayArea(const FBoxSphereBounds& Bounds);

	virtual bool IsActorInSpatialGameplayArea(const AActor* Actor);

	virtual bool IsActorInSpatialGameplayArea(const AActor* Actor, const FBoxSphereBounds& Bounds, const bool bFlag);

	virtual bool IsLocationInSpatialGameplayArea(const FVector& Location) const;

	virtual bool OverlapsSpatialGameplayArea(const FVector& Location, const FCollisionShape& Shape);

	virtual bool OverlapsSpatialGameplayArea(const UPrimitiveComponent* Component);

	virtual bool OverlapsSpatialGameplayArea(const AActor* Actor);

	virtual bool ShouldIgnoreTransientObjectLimits() const;

	virtual bool IsSavingAllowed() const;

	virtual void SetSavingAllowed(const bool bAllowSaving);

	virtual bool IsReadOnly() const;

	virtual void AddActorAtLocation(AActor* Actor, const FVector& Location);

	virtual TArray<AActor*> GetActorsWithinVolumeByClass(TSubclassOf<AActor> ActorClass) const;

	virtual bool GetActorsWithinVolume(TArray<AActor*>& OutActors) const;

	virtual UStaticMeshComponent* GetStaticMesh() const;

	virtual void QuerySpatialGameplayData(TFunction<void()> Callback);

	virtual bool HasSpawnPermission(const TObjectPtr<UObject>& Object);

	virtual bool IsPickupAllowed(const AActor* Actor);

	virtual bool FindPlayerStartTransform(const AController* Controller, FVector& OutLocation, FRotator& OutRotation, bool* bOutFound);

	virtual void SetSpatialLoadingStateIfAuthority(ESpatialLoadingState NewState);

	virtual ESpatialLoadingState GetSpatialLoadingState() const;

	virtual void ClearSpatialGameplayArea(TSharedPtr<FSpatialGameplayClearContext> Context);

	virtual void ReleaseFrozenPlayers();

	virtual void SetSpatialLoadingState(ESpatialLoadingState NewState);

	virtual bool GetSpatialGameplayFlag() const;

	virtual void SetSpatialGameplayFlag(const bool bFlag);

	virtual EFortVolumeType GetFortVolumeType() const;

	virtual ULevel* GetSpatialGameplayLevel() const;

	virtual void GetSpatialGameplayProjectId(FString& OutProjectId) const;

	virtual FString GetSpatialGameplayInterfaceName() const;

	virtual FName GetSpatialGameplayInterfaceFName() const;

	virtual FName GetSpatialGameplayInterfaceFName();

	virtual const AActor* GetSpatialGameplayActor() const;

	virtual AActor* GetSpatialGameplayActor();

	virtual bool IsSpatialGameplayReady() const;
};
