// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "FortAnimNotify_PlayEmojiItem.generated.h"

UCLASS(HideCategories=("Object"), meta=(DisplayName="Play EmojiItem"))
class UFortAnimNotify_PlayEmojiItem : public UAnimNotify
{
	GENERATED_BODY()

public:
	UFortAnimNotify_PlayEmojiItem();

	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;

};

