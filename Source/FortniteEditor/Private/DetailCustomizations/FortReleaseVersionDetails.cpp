// Copyright Epic Games, Inc. All Rights Reserved.

#include "DetailCustomizations/FortReleaseVersionDetails.h"
#include "DetailWidgetRow.h"
#include "FortReleaseVersionManager.h"
#include "PropertyCustomizationHelpers.h"
#include "PropertyHandle.h"
#include "ScopedTransaction.h"
#include "Widgets/SToolTip.h"

#define LOCTEXT_NAMESPACE "FortReleaseVersionDetails"

void FFortReleaseVersionDetails::CustomizeHeader(TSharedRef<IPropertyHandle> InStructPropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils& StructCustomizationUtils)
{
	StructPropertyHandle = InStructPropertyHandle;

	if (ensure(StructPropertyHandle->IsValidHandle()))
	{
		HeaderRow
			.NameContent()
			[
				StructPropertyHandle->CreatePropertyNameWidget()
			]
			.ValueContent()
			.MinDesiredWidth(512.0f)
			[
				PropertyCustomizationHelpers::MakePropertyComboBox(
					StructPropertyHandle,
					FOnGetPropertyComboBoxStrings::CreateStatic(&FFortReleaseVersionDetails::GeneratePossibleValues),
					FOnGetPropertyComboBoxValue::CreateSP(this, &FFortReleaseVersionDetails::GetCurrentValueString),
					FOnPropertyComboBoxValueSelected::CreateSP(this, &FFortReleaseVersionDetails::OnValueSelected))
			];
	}
}

void FFortReleaseVersionDetails::CustomizeChildren(TSharedRef<IPropertyHandle> InStructPropertyHandle, IDetailChildrenBuilder& StructBuilder, IPropertyTypeCustomizationUtils& StructCustomizationUtils)
{
}

void FFortReleaseVersionDetails::GeneratePossibleValues(TArray<TSharedPtr<FString>>& OutComboBoxStrings, TArray<TSharedPtr<SToolTip>>& OutToolTips, TArray<bool>& OutRestrictedItems)
{
	for (const FFortReleaseVersion& Version : FFortReleaseVersionManager::Get().GetAllVersions())
	{
		const FText VersionText = Version.GetDisplayTextForUIPurposes();

		OutComboBoxStrings.Add(MakeShared<FString>(VersionText.ToString()));
		OutToolTips.Add(SNew(SToolTip).Text(VersionText));
		OutRestrictedItems.Add(false);
	}
}

FString FFortReleaseVersionDetails::GetCurrentValueString() const
{
	TArray<const void*> RawData;
	StructPropertyHandle->AccessRawData(RawData);

	FString Result;
	for (const void* RawPtr : RawData)
	{
		const FName* NameVal = reinterpret_cast<const FName*>(RawPtr);
		if (ensure(NameVal))
		{
			const FString NameString = NameVal->ToString();
			if (Result.IsEmpty())
			{
				Result = NameString;
			}
			else if (Result != NameString)
			{
				Result = TEXT("Multiple Values");
				break;
			}
		}
	}

	return Result;
}

void FFortReleaseVersionDetails::OnValueSelected(const FString& SelectedValue)
{
	TArray<void*> RawData;
	StructPropertyHandle->AccessRawData(RawData);

	if (SelectedValue != GetCurrentValueString())
	{
		const FScopedTransaction Transaction(LOCTEXT("SetVersionTransaction", "Set Release Version"));

		StructPropertyHandle->NotifyPreChange();

		const FName NewVersionName(*SelectedValue);
		for (void* RawPtr : RawData)
		{
			FName* NameVal = reinterpret_cast<FName*>(RawPtr);
			if (ensure(NameVal))
			{
				*NameVal = NewVersionName;
			}
		}

		StructPropertyHandle->NotifyPostChange(EPropertyChangeType::ValueSet);
	}
}

TSharedRef<IPropertyTypeCustomization> FFortReleaseVersionDetails::MakeInstance()
{
	return MakeShareable(new FFortReleaseVersionDetails);
}

#undef LOCTEXT_NAMESPACE
