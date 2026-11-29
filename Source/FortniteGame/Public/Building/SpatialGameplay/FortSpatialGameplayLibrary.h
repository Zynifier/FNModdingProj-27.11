// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "FortSpatialGameplayLibrary.generated.h"

class AActor;
class APlayerState;
class IFortSpatialGameplayInterface;
class UActorComponent;

UCLASS(MinimalAPI, meta=(ScriptName="SpatialGameplayLibrary"))
class UFortSpatialGameplayLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="SpatialGameplay", meta=(DeterminesOutputType="ComponentType", DynamicOutputParam="OutComponents"))
	static bool GetComponentsFromSpatialGameplayInterfaceByClass(const TScriptInterface<IFortSpatialGameplayInterface>& SpatialGameplayInterface, const TSubclassOf<UActorComponent> ComponentType, TArray<UActorComponent*>& OutComponents);

	UFUNCTION(BlueprintPure, Category="SpatialGameplay")
	static FName GetSpatialGameplayInterfaceFNameForActor(const AActor* Actor);

	static IFortSpatialGameplayInterface* GetSpatialGameplayInterfaceForPlayerState(const APlayerState* PlayerState);

	static IFortSpatialGameplayInterface* GetSpatialGameplayInterfaceForActorWithComponent(AActor* Actor, const TSubclassOf<UActorComponent>& ComponentClass);

	static UActorComponent* GetComponentFromSpatialGameplayInterface(IFortSpatialGameplayInterface* SpatialGameplayInterface, const TSubclassOf<UActorComponent>& ComponentClass);

};

