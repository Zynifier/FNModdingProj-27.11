// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "FortAsyncAction_TimeOfDayManagerReady.generated.h"

class AActor;
class AGameStateBase;
class IFortTimeOfDayManagerInterface;
class UFortAsyncAction_TimeOfDayManagerReady;
class UObject;
class UWorld;

UDELEGATE()
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FTimeOfDayManagerReadyAsyncDelegate, TScriptInterface<IFortTimeOfDayManagerInterface>, TimeOfDayManager);

UCLASS()
class UFortAsyncAction_TimeOfDayManagerReady : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:
	virtual void Activate() override;

	UFUNCTION(BlueprintCallable, meta=(BlueprintInternalUseOnly="true", WorldContext="WorldContextObject"))
	static UFortAsyncAction_TimeOfDayManagerReady* GetTimeOfDayManagerReady(UObject* WorldContextObject);

	UPROPERTY(BlueprintAssignable)
	FTimeOfDayManagerReadyAsyncDelegate OnReady;

private:
	void HandleGameStateSet(AGameStateBase* GameState);

	void HandleTimeOfDayManagerSet(TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager);

	void NotifyTimeOfDayManagerReady(TWeakObjectPtr<AActor> WeakTimeOfDayManager);

	TWeakObjectPtr<UWorld> WorldPtr;

};
