// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Templates/SubclassOf.h"
#include "CustomCharacterPartData.generated.h"

class UAnimInstance;

UCLASS(EditInlineNew)
class UCustomCharacterPartData : public UObject
{
	GENERATED_BODY()

public:
	virtual TSubclassOf<UAnimInstance> GetAnimClass() const;
	virtual TSoftClassPtr<UAnimInstance> GetSoftAnimClass() const;
	virtual TSubclassOf<UAnimInstance> GetFrontEndAnimClass() const;
	virtual TSubclassOf<UAnimInstance> GetMannequinAnimClass() const;

protected:
	static TSubclassOf<UAnimInstance> LoadAnimClass(const TSoftClassPtr<UAnimInstance>& AnimClassPtr);

};

