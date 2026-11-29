// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/AI/WorldConditions/FortWorldConditionTimeOfDay.h"
#include "Components/FortPlayspaceMembershipActorComponent.h"
#include "Engine/World.h"
#include "FortKismetLibrary.h"
#include "GameFramework/Actor.h"
#include "TimeOfDay/FortDayPhase.h"
#include "WorldConditionContext.h"
#include "WorldConditionSchema.h"

TObjectPtr<const UStruct>* FFortWorldConditionTimeOfDay::GetRuntimeStateType() const
{
	static TObjectPtr<const UStruct> Ptr{UFortWorldConditionTimeOfDayState::StaticClass()};
	return &Ptr;
}

#if WITH_EDITOR
FText FFortWorldConditionTimeOfDay::GetDescription() const
{
	return FText::FromString(TEXT("(Fortnite) Match Time Of Day (TOD)"));
}
#endif

bool FFortWorldConditionTimeOfDay::Initialize(const UWorldConditionSchema& Schema)
{
	Schema.ResolveContextDataRef<AActor>(ActorContextRef);
	bCanBeCached = Schema.GetContextDataTypeByRef(ActorContextRef) == EWorldConditionContextDataType::Persistent;
	return true;
}

bool FFortWorldConditionTimeOfDay::Activate(const FWorldConditionContext& Context) const
{
	UFortWorldConditionTimeOfDayState& State = Context.GetState(*this);
	return State.Activate(Context, *this);
}

FWorldConditionResult FFortWorldConditionTimeOfDay::IsTrue(const FWorldConditionContext& Context) const
{
	const UFortWorldConditionTimeOfDayState& State = Context.GetState(*this);

	IFortTimeOfDayManagerInterface* TimeOfDayManager = State.TimeOfDayManager.Get();
	if (TimeOfDayManager == nullptr
		&& ActorContextRef.IsValid()
		&& Context.GetContextDataType(ActorContextRef) == EWorldConditionContextDataType::Dynamic)
	{
		TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(Context.GetContextDataPtr<AActor>(ActorContextRef)).GetInterface();
	}

	FWorldConditionResult Result(EWorldConditionResultValue::IsFalse, bCanBeCached);
	if (TimeOfDayManager)
	{
		const int32 DayPhaseBit = 1 << (int32)TimeOfDayManager->GetCurrentDayPhase();
		if ((ValidTimesOfDay & DayPhaseBit) == DayPhaseBit)
		{
			Result.Value = EWorldConditionResultValue::IsTrue;
		}
	}

	return Result;
}

void FFortWorldConditionTimeOfDay::Deactivate(const FWorldConditionContext& Context) const
{
	UFortWorldConditionTimeOfDayState& State = Context.GetState(*this);

	if (UWorld* World = Context.GetWorld())
	{
		World->OnWorldBeginPlay.RemoveAll(&State);
	}

	ensure(State.InvalidationHandle.IsValid());
	State.InvalidationHandle = FWorldConditionResultInvalidationHandle();

	if (UFortPlayspaceMembershipActorComponent* PlayspaceMembershipComponent = State.PlayspaceMembershipComponent.Get())
	{
		PlayspaceMembershipComponent->OnFortPlayspaceMembershipChangedNative.RemoveAll(&State);
	}
	State.PlayspaceMembershipComponent.Reset();

	State.SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface>());
	State.TimeOfDayManagerSource = EFortWorldConditionTimeOfDayManagerSource::None;
}

bool UFortWorldConditionTimeOfDayState::Activate(const FWorldConditionContext& Context, const FFortWorldConditionTimeOfDay& Condition)
{
	ensure(!InvalidationHandle.IsValid());

	TimeOfDayManagerSource = EFortWorldConditionTimeOfDayManagerSource::None;
	InvalidationHandle = Context.GetInvalidationHandle(Condition);
	SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface>());

	AActor* ContextActor = nullptr;
	if (!Condition.ActorContextRef.IsValid())
	{
		TimeOfDayManagerSource = EFortWorldConditionTimeOfDayManagerSource::Global;
	}
	else
	{
		if (Context.GetContextDataType(Condition.ActorContextRef) == EWorldConditionContextDataType::Persistent)
		{
			ContextActor = Context.GetContextDataPtr<AActor>(Condition.ActorContextRef);
			if (ContextActor == nullptr)
			{
				return false;
			}
			TimeOfDayManagerSource = EFortWorldConditionTimeOfDayManagerSource::ContextActor;
		}
		else
		{
			TimeOfDayManagerSource = EFortWorldConditionTimeOfDayManagerSource::DynamicContextActor;
		}

		if (TimeOfDayManagerSource == EFortWorldConditionTimeOfDayManagerSource::DynamicContextActor)
		{
			return true;
		}
	}

	if (UWorld* World = Context.GetWorld())
	{
		if (World->bBegunPlay)
		{
			HandleOnWorldBeginPlay(Context.GetOwner(), ContextActor);
			return true;
		}

		World->OnWorldBeginPlay.AddUObject(this, &UFortWorldConditionTimeOfDayState::HandleOnWorldBeginPlay, TWeakObjectPtr<const UObject>(Context.GetOwner()), TWeakObjectPtr<AActor>(ContextActor));
		return true;
	}

	return false;
}

void UFortWorldConditionTimeOfDayState::HandleOnWorldBeginPlay(TWeakObjectPtr<const UObject> Owner, TWeakObjectPtr<AActor> ContextActor)
{
	AActor* Actor = ContextActor.Get();

	if (TimeOfDayManagerSource == EFortWorldConditionTimeOfDayManagerSource::ContextActor)
	{
		if (Actor)
		{
			APlayspace* BoundPlayspace = nullptr;
			UFortPlayspaceMembershipActorComponent* MembershipComponent = UFortPlayspaceMembershipActorComponent::FindOrCreatePlayspaceMembershipActorComponentOnActor(Actor);
			if (ensure(MembershipComponent))
			{
				PlayspaceMembershipComponent = MembershipComponent;
				MembershipComponent->OnFortPlayspaceMembershipChangedNative.AddUObject(this, &UFortWorldConditionTimeOfDayState::HandlePlayspaceMembershipChanged, ContextActor);
				BoundPlayspace = MembershipComponent->GetBoundPlayspace();
			}

			HandlePlayspaceMembershipChanged(BoundPlayspace, ContextActor);
		}
	}
	else if (TimeOfDayManagerSource == EFortWorldConditionTimeOfDayManagerSource::Global)
	{
		TScriptInterface<IFortTimeOfDayManagerInterface> GlobalTimeOfDayManager = UFortKismetLibrary::GetGlobalTimeOfDayManager(const_cast<UObject*>(Owner.Get()));
		if (GlobalTimeOfDayManager)
		{
			SetTimeOfDayManager(GlobalTimeOfDayManager);
		}
	}
}

void UFortWorldConditionTimeOfDayState::HandlePlayspaceMembershipChanged(APlayspace* NewBoundPlayspace, TWeakObjectPtr<AActor> ContextActor)
{
	SetTimeOfDayManager(UFortKismetLibrary::GetContextualTimeOfDayManager(ContextActor.Get()));
	InvalidationHandle.InvalidateResult();
}

void UFortWorldConditionTimeOfDayState::HandleTimeOfDayPhaseChange(EFortDayPhase CurrentDayPhase, EFortDayPhase PreviousDayPhase, bool bAtCreation)
{
	InvalidationHandle.InvalidateResult();
}

void UFortWorldConditionTimeOfDayState::SetTimeOfDayManager(TScriptInterface<IFortTimeOfDayManagerInterface> NewTimeOfDayManager)
{
	IFortTimeOfDayManagerInterface* PreviousTimeOfDayManager = TimeOfDayManager.Get();
	if (PreviousTimeOfDayManager != NewTimeOfDayManager.GetInterface())
	{
		if (PreviousTimeOfDayManager)
		{
			PreviousTimeOfDayManager->RemoveDayPhaseChangedDelegate(this);
		}

		TimeOfDayManager = NewTimeOfDayManager;

		if (NewTimeOfDayManager)
		{
			FDayNightPhaseChangeBlueprintEventSignature DayPhaseChangedDelegate;
			DayPhaseChangedDelegate.BindDynamic(this, &UFortWorldConditionTimeOfDayState::HandleTimeOfDayPhaseChange);
			NewTimeOfDayManager->AddDayPhaseChangedDelegate(DayPhaseChangedDelegate, false);
		}
	}
}
