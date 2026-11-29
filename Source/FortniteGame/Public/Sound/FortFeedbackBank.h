// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Sound/FortFeedbackManager.h"
#include "FortFeedbackBank.generated.h"

UCLASS()
class UFortFeedbackBank : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UFortFeedbackBank(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, Category="Feedback")
	TArray<FFortFeedbackActionBankDefined> BankDefinedFeedbackEvents;

protected:
	UPROPERTY(EditAnywhere, EditFixedSize, Category="Feedback")
	TArray<FFortFeedbackAction> FeedbackEvents;

	TMap<FName, int32> FeedbackEventsLookup;

	TMap<FName, int32> BankDefinedFeedbackEventsLookup;

public:
	const FFortFeedbackAction* FindFeedbackAction(const FFortFeedbackHandle& Handle) const;

	virtual void PostLoad() override;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

protected:
	void MapBankDefinedEvents();

};
