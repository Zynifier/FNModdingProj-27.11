// Copyright Epic Games, Inc. All Rights Reserved.

#include "Sound/FortFeedbackBank.h"
#include "FortniteGame.h"
#include "Sound/SoundBase.h"
#include "UObject/UnrealType.h"

static const TCHAR* const CanonicalFeedbackEventNames[] =
{
	TEXT("FortUnderAttack"),
	TEXT("Nightfall"),
	TEXT("Daybreak"),
	TEXT("SpottedHusk"),
	TEXT("SpottedSmasher"),
	TEXT("SpottedTroll"),
	TEXT("SpottedTaker"),
	TEXT("SpottedFlinger"),
	TEXT("SpottedPlayer"),
	TEXT("SpottedRiftOpening"),
	TEXT("Died"),
	TEXT("PlayerDied"),
	TEXT("KilledEnemy"),
	TEXT("KilledEnemyCritical"),
	TEXT("TookDamage"),
	TEXT("TookDamageLarge"),
	TEXT("LowHealth"),
	TEXT("ReplenishedHealth"),
	TEXT("OutOfAmmo"),
	TEXT("FoundAmmo"),
	TEXT("FoundWeapon"),
	TEXT("FoundHealth"),
	TEXT("EnterBuildMode"),
	TEXT("EnterCombatMode"),
	TEXT("CannotPerformAction"),
	TEXT("Spawn"),
	TEXT("Search"),
	TEXT("Fall"),
	TEXT("ThirtySecondsUntilNight"),
	TEXT("TwoMinutesUntilNight"),
	TEXT("ThirtySecondsUntilDawn"),
	TEXT("BreatherStarted"),
	TEXT("BreatherEnded"),
	TEXT("OutOfStamina"),
	TEXT("GiftSent"),
	TEXT("GiftReceived"),
	TEXT("Stunned"),
	TEXT("MarkedForDeath"),
	TEXT("LaunchInAir"),
	TEXT("CharacterSelected"),
	TEXT("LastClip"),
	TEXT("Resurrected"),
	TEXT("FortBuildingDestroyed"),
};

UFortFeedbackBank::UFortFeedbackBank(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	for (const TCHAR* EventNameString : CanonicalFeedbackEventNames)
	{
		FFortFeedbackAction Action;
		Action.Handle.EventName = FName(EventNameString);
		FeedbackEvents.Add(Action);
	}
}

const FFortFeedbackAction* UFortFeedbackBank::FindFeedbackAction(const FFortFeedbackHandle& Handle) const
{
	const int32* EventIndex = FeedbackEventsLookup.Find(Handle.EventName);
	if (EventIndex != nullptr)
	{
		return FeedbackEvents.GetData() + *EventIndex;
	}

	const int32* BankEventIndex = BankDefinedFeedbackEventsLookup.Find(Handle.EventName);
	if (BankEventIndex != nullptr)
	{
		return BankDefinedFeedbackEvents.GetData() + *BankEventIndex;
	}

	return nullptr;
}

void UFortFeedbackBank::PostLoad()
{
	Super::PostLoad();

	TArray<FFortFeedbackAction> PreviousFeedbackEvents = FeedbackEvents;
	FeedbackEvents.Empty();

	for (const TCHAR* EventNameString : CanonicalFeedbackEventNames)
	{
		const FName EventName(EventNameString);
		FFortFeedbackAction Action;
		const int32 PreviousIndex = PreviousFeedbackEvents.IndexOfByPredicate([EventName](const FFortFeedbackAction& Previous)
		{
			return Previous.Handle.EventName == EventName;
		});
		if (PreviousIndex != INDEX_NONE)
		{
			Action.Handle = PreviousFeedbackEvents[PreviousIndex].Handle;
			Action.Lines = PreviousFeedbackEvents[PreviousIndex].Lines;
			PreviousFeedbackEvents.RemoveAt(PreviousIndex);
		}
		else
		{
			Action.Handle.EventName = EventName;
		}

		Action.Handle.bReadOnly = true;
		FeedbackEvents.Add(Action);
	}

	for (int32 PreviousIndex = 0; PreviousIndex < PreviousFeedbackEvents.Num(); ++PreviousIndex)
	{
		const FFortFeedbackAction& Previous = PreviousFeedbackEvents[PreviousIndex];
		bool bHasValidLine = false;
		for (const FFortFeedbackLine& Line : Previous.Lines)
		{
			if (Line.Audio.IsValid())
			{
				bHasValidLine = true;
				break;
			}
		}

		if (bHasValidLine)
		{
			FFortFeedbackActionBankDefined BankDefined = FFortFeedbackActionBankDefined();
			BankDefined.Handle = Previous.Handle;
			BankDefined.Lines = Previous.Lines;
			BankDefined.Handle.bReadOnly = false;
			BankDefined.Handle.bBankDefined = true;
			BankDefinedFeedbackEvents.Add(BankDefined);
		}
	}

	FeedbackEventsLookup.Empty();
	for (const TCHAR* EventNameString : CanonicalFeedbackEventNames)
	{
		const FName EventName(EventNameString);
		const int32 EventIndex = FeedbackEvents.IndexOfByPredicate([EventName](const FFortFeedbackAction& Action)
		{
			return Action.Handle.EventName == EventName;
		});
		if (EventIndex != INDEX_NONE)
		{
			FeedbackEventsLookup.Add(EventName, EventIndex);
		}
	}

	MapBankDefinedEvents();
}

#if WITH_EDITOR
void UFortFeedbackBank::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName BankDefinedName(TEXT("BankDefinedFeedbackEvents"));
	const FName PropertyName = PropertyChangedEvent.Property != nullptr ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	const FName MemberPropertyName = PropertyChangedEvent.MemberProperty != nullptr ? PropertyChangedEvent.MemberProperty->GetFName() : NAME_None;
	if (PropertyName == BankDefinedName || MemberPropertyName == BankDefinedName)
	{
		MapBankDefinedEvents();
		for (int32 BankEventIndex = 0; BankEventIndex < BankDefinedFeedbackEvents.Num(); ++BankEventIndex)
		{
			const FName EventName = BankDefinedFeedbackEvents[BankEventIndex].Handle.EventName;
			if (FeedbackEventsLookup.Find(EventName) != nullptr)
			{
				UE_LOG(LogFort, Warning, TEXT("Duplicate bank-defined feedback event name \"%s\" found. Consider renaming to avoid the name conflict."), *EventName.ToString());
			}
		}
	}

	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void UFortFeedbackBank::MapBankDefinedEvents()
{
	BankDefinedFeedbackEventsLookup.Empty();
	for (int32 BankEventIndex = 0; BankEventIndex < BankDefinedFeedbackEvents.Num(); ++BankEventIndex)
	{
		BankDefinedFeedbackEventsLookup.Add(BankDefinedFeedbackEvents[BankEventIndex].Handle.EventName, BankEventIndex);
	}
}
