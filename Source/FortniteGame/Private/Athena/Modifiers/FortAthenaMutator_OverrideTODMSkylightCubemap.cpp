// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/Modifiers/FortAthenaMutator_OverrideTODMSkylightCubemap.h"
#include "FortKismetLibrary.h"

EFortMutatorReturnValue AFortAthenaMutator_OverrideTODMSkylightCubemap::GetSkyLightCubemapOverride(bool& bOutOverrideSkyLightCubemap)
{
	if (OverrideCubemapType != EOverrideCubemapType::Yes)
	{
		return EFortMutatorReturnValue::Ignore;
	}

	if (!UFortKismetLibrary::IsMobileGame(GetWorld()))
	{
		return EFortMutatorReturnValue::Ignore;
	}

	bOutOverrideSkyLightCubemap = true;
	return EFortMutatorReturnValue::OverrideReturn;
}
