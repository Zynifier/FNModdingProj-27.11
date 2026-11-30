// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceModule.h"
#include "Modules/ModuleManager.h"
#include "DaySequenceModifierComponent.h"
#if WITH_EDITOR
#include "EditorDelegates.h"
#endif

class FDaySequenceModule : public FDaySequenceModuleBase
{
public:
	virtual void StartupModule() override
	{
		FDaySequenceModuleBase::StartupModule();
#if WITH_EDITOR
		FEditorDelegates::OnEditorCameraMoved.AddRaw(this, &FDaySequenceModule::OnEditorCameraMoved);
#endif
	}

	virtual void ShutdownModule() override
	{
		FDaySequenceModuleBase::ShutdownModule();
#if WITH_EDITOR
		FEditorDelegates::OnEditorCameraMoved.RemoveAll(this);
#endif
	}

private:
#if WITH_EDITOR
	void OnEditorCameraMoved(const FVector& InLocation, const FRotator& InRotation, ELevelViewportType InViewportType, int32 InViewIndex)
	{
		if (InViewportType == LVT_Perspective)
		{
			UDaySequenceModifierComponent::SetEditorViewLocation(InLocation);
		}
	}
#endif
};

IMPLEMENT_MODULE(FDaySequenceModule, DaySequence);
