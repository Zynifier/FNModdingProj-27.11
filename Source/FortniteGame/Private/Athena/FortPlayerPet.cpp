// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/FortPlayerPet.h"

AFortPlayerPawn* AFortPlayerPet::GetFortPlayerPawn() const
{
	return nullptr;
}

void AFortPlayerPet::InitalizeFromItemDef(const UAthenaPetItemDefinition* InPetItemDef)
{
}

void AFortPlayerPet::OnRequestedCustomizationComplete(AFortPlayerPawn* Pawn)
{
}

void AFortPlayerPet::ReInitPetDisplay()
{
}

void AFortPlayerPet::ResetPetMaterials()
{
}

void AFortPlayerPet::PlayPetSound(const FGameplayTag& SoundTag)
{
}

void AFortPlayerPet::PlaySyncedPetMontage(UAnimMontage* Montage, UPetSyncedDanceItemDefinition* PetDance)
{
}

void AFortPlayerPet::StopSyncedPetMontage()
{
}
