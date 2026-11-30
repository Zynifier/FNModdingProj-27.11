// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DaySequenceProvider.generated.h"

class UDaySequence;

UCLASS()
class ADaySequenceProvider : public AActor
{
	GENERATED_BODY()

public:
	ADaySequenceProvider(const FObjectInitializer& ObjectInitializer);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	virtual TArrayView<const TObjectPtr<UDaySequence>> GetDaySequenceAssets() const;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Sequence", meta=(AllowedClasses="/Script/DaySequence.DaySequence"))
	TArray<TObjectPtr<UDaySequence>> DaySequenceAssets;

};
