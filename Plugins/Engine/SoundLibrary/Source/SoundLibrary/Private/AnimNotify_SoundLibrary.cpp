// Copyright Epic Games, Inc. All Rights Reserved.

#include "AnimNotify_SoundLibrary.h"
#include "Components/SkeletalMeshComponent.h"
#include "SoundLibrary.h"

void USoundLibraryAnimContext::ConfigureContext(AActor* OwningActor, UAnimSequenceBase* InAnimation, const FSoundLibraryAnimContextSettings& InSettings)
{
}

UAnimNotifyState_SoundLibrary::UAnimNotifyState_SoundLibrary(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SoundContext = nullptr;
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(254, 187, 38, 255);
#endif
	NotifyHelper = ObjectInitializer.CreateDefaultSubobject<USoundLibraryAnimNotifyHelper>(this, TEXT("SoundLibraryAnimNotifyHelper"));
}

void UAnimNotifyState_SoundLibrary::PostLoad()
{
	Super::PostLoad();

#if WITH_EDITORONLY_DATA
	if (NotifyHelper)
	{
		NotifyHelper->SetTestLibrary(Cast<USoundLibrary>(TestLibrary.Get()));
	}
#endif
}

#if WITH_EDITOR
void UAnimNotifyState_SoundLibrary::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property && PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UAnimNotifyState_SoundLibrary, TestLibrary))
	{
		if (NotifyHelper)
		{
			NotifyHelper->SetTestLibrary(TestLibrary.LoadSynchronous());
		}
	}
}
#endif

FString UAnimNotifyState_SoundLibrary::GetNotifyName_Implementation() const
{
	FString NotifyName;
	if (NotifyHelper && NotifyHelper->GetNotifyName(NotifyName, SoundContext))
	{
		return NotifyName;
	}

	return Super::GetNotifyName_Implementation();
}

void UAnimNotifyState_SoundLibrary::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration)
{
	HandleNotify(MeshComp, Animation, false);
}

void UAnimNotifyState_SoundLibrary::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	HandleNotify(MeshComp, Animation, true);
}

void UAnimNotifyState_SoundLibrary::HandleNotify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, bool bIsNotifyEnd)
{
	if (MeshComp && NotifyHelper)
	{
		NotifyHelper->UpdatePreviewLibrary(MeshComp, bIsNotifyEnd);
		NotifyHelper->PlayContext(SoundContext, MeshComp, Animation, bIsNotifyEnd);
	}
}

UAnimNotify_SoundLibrary::UAnimNotify_SoundLibrary(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SoundContext = nullptr;
#if WITH_EDITORONLY_DATA
	NotifyColor = FColor(254, 187, 38, 255);
#endif
	NotifyHelper = ObjectInitializer.CreateDefaultSubobject<USoundLibraryAnimNotifyHelper>(this, TEXT("SoundLibraryAnimNotifyHelper"));
}

void UAnimNotify_SoundLibrary::PostLoad()
{
	Super::PostLoad();

#if WITH_EDITORONLY_DATA
	if (NotifyHelper)
	{
		NotifyHelper->SetTestLibrary(Cast<USoundLibrary>(TestLibrary.Get()));
	}
#endif
}

#if WITH_EDITOR
void UAnimNotify_SoundLibrary::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property && PropertyChangedEvent.Property->GetFName() == GET_MEMBER_NAME_CHECKED(UAnimNotify_SoundLibrary, TestLibrary))
	{
		if (NotifyHelper)
		{
			NotifyHelper->SetTestLibrary(TestLibrary.LoadSynchronous());
		}
	}
}
#endif

FString UAnimNotify_SoundLibrary::GetNotifyName_Implementation() const
{
	FString NotifyName;
	if (NotifyHelper && NotifyHelper->GetNotifyName(NotifyName, SoundContext))
	{
		return NotifyName;
	}

	return Super::GetNotifyName_Implementation();
}

void UAnimNotify_SoundLibrary::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	if (!MeshComp || !NotifyHelper)
	{
		return;
	}

	if (USoundLibraryAnimContext* AnimContext = Cast<USoundLibraryAnimContext>(SoundContext))
	{
		AnimContext->bSupportsNotifyEnd = false;
	}

	NotifyHelper->UpdatePreviewLibrary(MeshComp, false);
	NotifyHelper->PlayContext(SoundContext, MeshComp, Animation, false);
}

#if WITH_EDITORONLY_DATA
void USoundLibraryAnimNotifyHelper::SetTestLibrary(USoundLibrary* InTestLibrary)
{
	if (TestLibrary != InTestLibrary)
	{
		if (TestLibrary)
		{
			TestLibrary = nullptr;
		}

		if (InTestLibrary)
		{
			TestLibrary = InTestLibrary;
			InTestLibrary->PreloadForPreview();
		}
	}
}
#endif

bool USoundLibraryAnimNotifyHelper::GetNotifyName(FString& OutNotifyName, USoundLibraryContext* SoundContext) const
{
	OutNotifyName.Empty();
	if (!SoundContext)
	{
		return false;
	}

	FGameplayTag EventName;
	if (!SoundContext->CreateEventName(EventName))
	{
		return false;
	}

	const FString EventNameString = EventName.ToString();
	if (!EventNameString.Split(TEXT("SoundLibrary."), nullptr, &OutNotifyName))
	{
		OutNotifyName = EventName.ToString();
	}

	return true;
}

void USoundLibraryAnimNotifyHelper::UpdatePreviewLibrary(USkeletalMeshComponent* MeshComp, bool bIsNotifyEnd)
{
}

void USoundLibraryAnimNotifyHelper::PlayContext(USoundLibraryContext* SoundContext, USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, bool bIsNotifyEnd)
{
}
