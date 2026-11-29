// Copyright Epic Games, Inc. All Rights Reserved.

#include "Customization/CustomCharacterPart.h"
#include "Animation/AnimInstance.h"
#include "Customization/CustomCharacterPartData.h"
#include "Engine/SkeletalMesh.h"

TSubclassOf<UAnimInstance> UCustomCharacterPart::GetAnimClass() const
{
	return AdditionalData ? AdditionalData->GetAnimClass() : TSubclassOf<UAnimInstance>();
}

EFortCustomPartType::Type UCustomCharacterPart::GetCharacterPartType() const
{
	return CharacterPartType;
}

TSoftObjectPtr<UParticleSystem> UCustomCharacterPart::GetEffectCascade() const
{
	return TSoftObjectPtr<UParticleSystem>();
}

TSoftObjectPtr<UNiagaraSystem> UCustomCharacterPart::GetEffectNiagara() const
{
	return TSoftObjectPtr<UNiagaraSystem>();
}

TSubclassOf<UAnimInstance> UCustomCharacterPart::GetFrontEndAnimClass() const
{
	return AdditionalData ? AdditionalData->GetFrontEndAnimClass() : TSubclassOf<UAnimInstance>();
}

FName UCustomCharacterPart::GetIdleFXSocketName() const
{
	return FName();
}

TSubclassOf<UAnimInstance> UCustomCharacterPart::GetMannequinAnimClass() const
{
	return AdditionalData ? AdditionalData->GetMannequinAnimClass() : TSubclassOf<UAnimInstance>();
}

TMap<int32, UMaterialInterface*> UCustomCharacterPart::GetMaterialOverridesByIndex()
{
	return TMap<int32, UMaterialInterface*>();
}

EFortCustomPartType::Type UCustomCharacterPart::GetPartType() const
{
	return CharacterPartType;
}

USkeletalMesh* UCustomCharacterPart::GetSkeletalMesh() const
{
	if (SkeletalMesh.IsNull())
	{
		return nullptr;
	}

	USkeletalMesh* LoadedSkeletalMesh = SkeletalMesh.Get();
	if (!LoadedSkeletalMesh)
	{
		LoadedSkeletalMesh = SkeletalMesh.LoadSynchronous();
		ensureMsgf(LoadedSkeletalMesh, TEXT("Failed to load asset pointer %s"), *SkeletalMesh.ToString());
	}

	return LoadedSkeletalMesh;
}

TSoftClassPtr<UAnimInstance> UCustomCharacterPart::GetSoftAnimClass() const
{
	return AdditionalData ? AdditionalData->GetSoftAnimClass() : TSoftClassPtr<UAnimInstance>();
}

bool UCustomCharacterPart::ShouldAutoActivate() const
{
	return false;
}
