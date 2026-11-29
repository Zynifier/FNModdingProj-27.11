// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "UObject/WeakInterfacePtr.h"
#include "WorldConditionBase.h"
#include "WorldConditionQuery.h"
#include "WorldConditionTypes.h"
#include "FortTimeOfDayManagerInterface.h"
#include "FortWorldConditionTimeOfDay.generated.h"

class AActor;
class APlayspace;
class UFortPlayspaceMembershipActorComponent;
class UFortWorldConditionTimeOfDayState;
enum class EFortDayPhase : uint8;

USTRUCT(meta=(DisplayName="(Fortnite) Match Time Of Day (TOD)"))
struct FFortWorldConditionTimeOfDay : public FWorldConditionCommonBase
{
	GENERATED_BODY()

	friend class UFortWorldConditionTimeOfDayState;

	using UStateType = UFortWorldConditionTimeOfDayState;

public:
	virtual TObjectPtr<const UStruct>* GetRuntimeStateType() const override;

#if WITH_EDITOR
	virtual FText GetDescription() const override;
#endif

	virtual bool Initialize(const UWorldConditionSchema& Schema) override;

	virtual bool Activate(const FWorldConditionContext& Context) const override;

	virtual FWorldConditionResult IsTrue(const FWorldConditionContext& Context) const override;

	virtual void Deactivate(const FWorldConditionContext& Context) const override;

protected:
	UPROPERTY(EditAnywhere, Category="Default", meta=(BaseClass="/Script/Engine.Actor"))
	FWorldConditionContextDataRef ActorContextRef;

	UPROPERTY(EditAnywhere, Category="Default", meta=(BitMask, BitmaskEnum="/Script/FortniteGame.EFortDayPhase"))
	int32 ValidTimesOfDay;

	bool bCanBeCached = false;

};

enum class EFortWorldConditionTimeOfDayManagerSource : int32
{
	None = 0,
	Global = 1,
	ContextActor = 2,
	DynamicContextActor = 3,
};

UCLASS()
class UFortWorldConditionTimeOfDayState : public UObject
{
	GENERATED_BODY()

	friend struct FFortWorldConditionTimeOfDay;

private:
	bool Activate(const FWorldConditionContext& Context, const FFortWorldConditionTimeOfDay& Condition);

	void HandleOnWorldBeginPlay(TWeakObjectPtr<const UObject> Owner, TWeakObjectPtr<AActor> ContextActor);

	void HandlePlayspaceMembershipChanged(APlayspace* NewBoundPlayspace, TWeakObjectPtr<AActor> ContextActor);

	UFUNCTION()
	void HandleTimeOfDayPhaseChange(EFortDayPhase CurrentDayPhase, EFortDayPhase PreviousDayPhase, bool bAtCreation);

	void SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager);

	EFortWorldConditionTimeOfDayManagerSource TimeOfDayManagerSource = EFortWorldConditionTimeOfDayManagerSource::None;

	FWorldConditionResultInvalidationHandle InvalidationHandle;

	TWeakObjectPtr<UFortPlayspaceMembershipActorComponent> PlayspaceMembershipComponent;

	TWeakInterfacePtr<IFortTimeOfDayManagerInterface> TimeOfDayManager;

};
