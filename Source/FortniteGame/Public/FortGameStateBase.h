// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FGF_GameState.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortGameStateBase.generated.h"

class IFortTimeOfDayManagerInterface;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnTimeOfDayManagerChanged, TScriptInterface<IFortTimeOfDayManagerInterface>);

UCLASS(MinimalAPI, HideCategories=("Input", "Movement", "Collision", "Rendering", "HLOD", "WorldPartition", "DataLayers", "Transformation"), ShowCategories=("Input|MouseInput", "Input|TouchInput"))
class AFortGameStateBase : public AFGF_GameState
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, BlueprintAuthorityOnly, Category="TimeOfDay")
	FORTNITEGAME_API TScriptInterface<IFortTimeOfDayManagerInterface> GetTimeOfDayManager() const;

	FORTNITEGAME_API virtual void SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface> InTimeOfDayManager);

	FOnTimeOfDayManagerChanged OnTimeOfDayManagerChanged;

protected:
	UFUNCTION()
	void OnRep_TimeOfDayManager();

	virtual void HandleTimeOfDayManagerChanged();

	UPROPERTY(Transient, ReplicatedUsing=OnRep_TimeOfDayManager)
	TScriptInterface<IFortTimeOfDayManagerInterface> FortTimeOfDayManager;

};
