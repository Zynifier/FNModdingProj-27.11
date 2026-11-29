// Copyright Epic Games, Inc. All Rights Reserved.

#include "DetailCustomizations/FortReleaseVersionDetails.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "FortReleaseVersion.h"
#include "FortReleaseVersionManager.h"
#include "Misc/MessageDialog.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "ToolMenus.h"
#include "Widgets/SNullWidget.h"

#define LOCTEXT_NAMESPACE "FortEditor"

class FFortniteEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();

	static void RegisterFortReleaseVersionSelector();
	static TSharedRef<SWidget> GenerateFortReleaseVersionMenu();
};

void FFortniteEditorModule::StartupModule()
{
	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.RegisterCustomPropertyTypeLayout(FFortReleaseVersion::StaticStruct()->GetFName(), FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FFortReleaseVersionDetails::MakeInstance));
	PropertyModule.NotifyCustomizationModuleChanged();

	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FFortniteEditorModule::RegisterMenus));
}

void FFortniteEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	if (FModuleManager::Get().IsModuleLoaded("PropertyEditor"))
	{
		FPropertyEditorModule& PropertyModule = FModuleManager::GetModuleChecked<FPropertyEditorModule>("PropertyEditor");
		PropertyModule.UnregisterCustomPropertyTypeLayout(FFortReleaseVersion::StaticStruct()->GetFName());
	}
}

void FFortniteEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	RegisterFortReleaseVersionSelector();
}

void FFortniteEditorModule::RegisterFortReleaseVersionSelector()
{
	UToolMenu* PlayToolBar = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	FToolMenuSection& PlaySection = PlayToolBar->FindOrAddSection("Play");

	FToolMenuEntry FortReleaseVersionSelectorEntry = FToolMenuEntry::InitComboButton(
		"FortReleaseVersionSelector",
		FUIAction(),
		FOnGetContent::CreateStatic(&FFortniteEditorModule::GenerateFortReleaseVersionMenu),
		TAttribute<FText>::CreateLambda([]()
		{
			return FText::Format(LOCTEXT("FortReleaseVersionSelector_Label", "Version: {0}"), FFortReleaseVersionManager::Get().GetCurrentVersion().GetDisplayTextForUIPurposes());
		}),
		LOCTEXT("FortReleaseVersionSelector_Tooltip", "Change the FortReleaseVersion. Only changeable in Main."),
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Versions"),
		false);
	FortReleaseVersionSelectorEntry.StyleNameOverride = "CalloutToolbar";
	PlaySection.AddEntry(FortReleaseVersionSelectorEntry);
}

TSharedRef<SWidget> FFortniteEditorModule::GenerateFortReleaseVersionMenu()
{
	if (FFortReleaseVersionManager::Get().CanOverrideCurrentVersion())
	{
		FMenuBuilder MenuBuilder(true, nullptr);

		auto AddVersionMenuEntry = [](FMenuBuilder& InMenuBuilder, const FFortReleaseVersion& Version, bool bIsDefaultVersion)
		{
			FText Label;
			if (bIsDefaultVersion)
			{
				Label = FText::Format(LOCTEXT("FortReleaseVersionSelectorDefaultVersionFormat", "{0} (Default)"), Version.GetDisplayTextForUIPurposes());
			}
			else
			{
				Label = Version.GetDisplayTextForUIPurposes();
			}

			InMenuBuilder.AddMenuEntry(
				Label,
				FText(),
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateLambda([Version]()
				{
					bool bShouldChangeVersion = true;

					const FFortReleaseVersion CurrentVersion = FFortReleaseVersionManager::Get().GetCurrentVersion();
					if (!(Version == CurrentVersion))
					{
						FText Message;
						if (Version < CurrentVersion)
						{
							Message = LOCTEXT("LowerFortReleaseVersionMessage", "The selected version is older than the current version. You'll need to restart the editor for this change to fully take effect. Proceed?");
						}
						else
						{
							const TArray<FFortReleaseVersion> RestartVersions = { FFortReleaseVersionManager::Get().GetVersionFromString(TEXT("23.00")) };

							const int32 SelectedRestartIndex = RestartVersions.IndexOfByPredicate([&Version](const FFortReleaseVersion& RestartVersion)
							{
								return Version < RestartVersion;
							});
							const int32 CurrentRestartIndex = RestartVersions.IndexOfByPredicate([&CurrentVersion](const FFortReleaseVersion& RestartVersion)
							{
								return CurrentVersion < RestartVersion;
							});

							if (SelectedRestartIndex != CurrentRestartIndex)
							{
								Message = LOCTEXT("RestartFortReleaseVersionMessage", "The selected version requires a restart. You'll need to restart the editor for this change to fully take effect. Proceed?");
							}
						}

						if (!Message.IsEmpty())
						{
							bShouldChangeVersion = FMessageDialog::Open(EAppMsgType::YesNo, Message) == EAppReturnType::Yes;
						}

						if (bShouldChangeVersion)
						{
							FFortReleaseVersionManager::Get().SetCurrentVersion(Version);
						}
					}
				})));
		};

		int32 NumRecentVersions = 15;
		int32 FirstVersionIndex = 1;

		const TArray<FFortReleaseVersion>& AllVersions = FFortReleaseVersionManager::Get().GetAllVersions();
		const FFortReleaseVersion DefaultVersion = FFortReleaseVersionManager::Get().GetDefaultVersion();

		for (int32 Index = AllVersions.Num() - 1; Index >= FirstVersionIndex; --Index)
		{
			if (Index < AllVersions.Num() - NumRecentVersions)
			{
				break;
			}

			AddVersionMenuEntry(MenuBuilder, AllVersions[Index], AllVersions[Index] == DefaultVersion);
		}

		if (AllVersions.Num() > NumRecentVersions)
		{
			MenuBuilder.AddSubMenu(
				LOCTEXT("FortReleaseVersionSelectorOlderVersions", "Older Versions"),
				LOCTEXT("FortReleaseVersionSelectorOlderVersions_Tooltip", "Select older versions to use as the FortReleaseVersion"),
				FNewMenuDelegate::CreateLambda([AddVersionMenuEntry, NumRecentVersions, FirstVersionIndex, DefaultVersion](FMenuBuilder& SubMenuBuilder)
				{
					const TArray<FFortReleaseVersion>& Versions = FFortReleaseVersionManager::Get().GetAllVersions();
					for (int32 Index = Versions.Num() - NumRecentVersions - 1; Index >= FirstVersionIndex; --Index)
					{
						AddVersionMenuEntry(SubMenuBuilder, Versions[Index], Versions[Index] == DefaultVersion);
					}
				}));
		}

		return MenuBuilder.MakeWidget();
	}

	return SNullWidget::NullWidget;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FFortniteEditorModule, FortniteEditor);
