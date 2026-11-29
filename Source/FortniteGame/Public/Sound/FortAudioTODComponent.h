// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/WeakInterfacePtr.h"
#include "Components/FortGameStateComponent.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortAudioTODComponent.generated.h"

enum class EFortDayPhase : uint8;

UCLASS(MinimalAPI, BlueprintType, Blueprintable, HideCategories=("Trigger", "PhysicsVolume"))
class UFortAudioTODComponent : public UFortGameStateComponent
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnDayPhaseChanged(EFortDayPhase CurrentDayPhase, EFortDayPhase PreviousDayPhase, bool bAtCreation);

private:
	void OnTimeOfDayManagerUpdated(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager);

	void SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager);

	FDelegateHandle TimeOfDayManagerUpdatedHandle;

	FGameplayTag DayPhaseTag;

	TWeakInterfacePtr<IFortTimeOfDayManagerInterface> TimeOfDayManager;

};
