// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Math/MathFwd.h"
#include "FortHLODStaticMeshActor.generated.h"

class UMaterialInstance;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(MinimalAPI)
class AFortHLODSMActor : public AActor
{
	GENERATED_BODY()

	friend class UFortLevelOverlayManager;

public:
	AFortHLODSMActor(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintPure, Category="HLODSMActor")
	FName GetActorFName() const;

	UPROPERTY(VisibleAnywhere, Category="FortHLODSMActor")
	FName ActorFName;

	UPROPERTY(VisibleAnywhere, Category="FortHLODSMActor")
	FVector UniqueWorldLocation;

	UPROPERTY(VisibleAnywhere, Category="FortHLODSMActor")
	uint8 bIsDynamic : 1;

	UPROPERTY(VisibleAnywhere, Category="FortHLODSMActor")
	uint8 bStartHidden : 1;

	void SetHLODVisibility(bool bVisible);

	virtual void PreSave(FObjectPreSaveContext ObjectSaveContext) override;
	virtual void PostLoad() override;
	virtual void Serialize(FStructuredArchive::FRecord Record) override;
	virtual void Serialize(FArchive& Ar) override;
	virtual bool NeedsLoadForServer() const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PostInitializeComponents() override;
	virtual void PostRegisterAllComponents() override;

private:
	int32 HLODIndex;

protected:
	UPROPERTY()
	float MaxDrawDistanceMultiplier;

	UPROPERTY()
	TSoftObjectPtr<UStaticMesh> HLODStaticMesh;

	UPROPERTY(Export, meta=(EditInline="true"))
	TObjectPtr<UStaticMeshComponent> StaticMeshComponent;

	UPROPERTY()
	FName OverlayLevelName;

private:
	bool LoadHLODStaticMesh(float DeltaTime);

	void SetHLODStaticMesh(UStaticMesh* StaticMesh);

	void ConfigureStaticMeshComponent(UStaticMeshComponent* Component);

#if WITH_EDITOR
	void MakeMaterialDithering(UMaterialInstance* MaterialInstance);
#endif

};
