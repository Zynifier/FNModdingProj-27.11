// Copyright Epic Games, Inc. All Rights Reserved.

#include "Customization/CustomCharacterBodyPartData.h"
#include "Animation/AnimInstance.h"

TSoftClassPtr<UAnimInstance> UCustomCharacterBodyPartData::GetSoftAnimClass() const
{
	return AnimClass;
}

TSubclassOf<UAnimInstance> UCustomCharacterBodyPartData::GetFrontEndAnimClass() const
{
	if (const TSubclassOf<UAnimInstance> LoadedFrontEndAnimClass = LoadAnimClass(FrontEndAnimClass))
	{
		return LoadedFrontEndAnimClass;
	}

	return GetAnimClass();
}

TSubclassOf<UAnimInstance> UCustomCharacterBodyPartData::GetMannequinAnimClass() const
{
	if (const TSubclassOf<UAnimInstance> LoadedMannequinAnimClass = LoadAnimClass(MannequinAnimClass))
	{
		return LoadedMannequinAnimClass;
	}

	return GetAnimClass();
}
