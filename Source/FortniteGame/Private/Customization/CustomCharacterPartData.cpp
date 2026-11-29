// Copyright Epic Games, Inc. All Rights Reserved.

#include "Customization/CustomCharacterPartData.h"
#include "Animation/AnimInstance.h"

TSubclassOf<UAnimInstance> UCustomCharacterPartData::GetAnimClass() const
{
	return LoadAnimClass(GetSoftAnimClass());
}

TSoftClassPtr<UAnimInstance> UCustomCharacterPartData::GetSoftAnimClass() const
{
	return TSoftClassPtr<UAnimInstance>();
}

TSubclassOf<UAnimInstance> UCustomCharacterPartData::GetFrontEndAnimClass() const
{
	return TSubclassOf<UAnimInstance>();
}

TSubclassOf<UAnimInstance> UCustomCharacterPartData::GetMannequinAnimClass() const
{
	return TSubclassOf<UAnimInstance>();
}

TSubclassOf<UAnimInstance> UCustomCharacterPartData::LoadAnimClass(const TSoftClassPtr<UAnimInstance>& AnimClassPtr)
{
	if (AnimClassPtr.IsNull())
	{
		return TSubclassOf<UAnimInstance>();
	}

	UClass* LoadedAnimClass = AnimClassPtr.Get();
	if (!LoadedAnimClass)
	{
		LoadedAnimClass = AnimClassPtr.LoadSynchronous();
		ensureMsgf(LoadedAnimClass, TEXT("Failed to load asset pointer %s"), *AnimClassPtr.ToString());
	}

	return LoadedAnimClass;
}
