// Copyright Epic Games, Inc. All Rights Reserved.

#include "Animation/FortAnimNotify_AudioComponentParameters.h"
#include "Components/FortGenericDataStoreManagerComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "FortniteGame.h"
#include "Pawns/FortPlayerPawn.h"
#include "Weapons/FortWeapon.h"

UFortAnimNotify_AudioComponentParameters::UFortAnimNotify_AudioComponentParameters()
{
	Source = EFortNotifyAudioParamsStoreSource::Weapon;
	ParameterGroupName = FName(TEXT("NotifyDrivenParams"));
	DataStoreName = NAME_None;
}

void UFortAnimNotify_AudioComponentParameters::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (UFortDataStore_AudioComponentParameters* DataStore = GetDataStore(MeshComp, Source, DataStoreName))
	{
		DataStore->SetParameters(ParameterGroupName, AudioParams);
	}
}

UFortDataStore_AudioComponentParameters* UFortAnimNotify_AudioComponentParameters::GetDataStore(USkeletalMeshComponent* MeshComp, EFortNotifyAudioParamsStoreSource Source, FName DataStoreName)
{
	if (Source != EFortNotifyAudioParamsStoreSource::Weapon)
	{
		if (Source != EFortNotifyAudioParamsStoreSource::Pawn && Source != EFortNotifyAudioParamsStoreSource::Controller)
		{
			ensureMsgf(false, TEXT("UFortAnimNotify_AudioComponentParameters::Notify - Unhandled audio param store source %i"), (int32)Source);
		}

		UE_LOG(LogFort, Warning, TEXT("Unimplemented source type specified for FortAnimNotify_AudioComponentParameters - defaulting to Weapon"));
	}

	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(MeshComp->GetOwner());
	if (!PlayerPawn || !PlayerPawn->CurrentWeapon)
	{
		return nullptr;
	}

	UFortGenericDataStoreManagerComponent* DataStoreManager = PlayerPawn->CurrentWeapon->FindComponentByClass<UFortGenericDataStoreManagerComponent>();
	if (!DataStoreManager)
	{
		return nullptr;
	}

	return Cast<UFortDataStore_AudioComponentParameters>(DataStoreManager->AddNamedStoreByType(DataStoreName, UFortDataStore_AudioComponentParameters::StaticClass()));
}
