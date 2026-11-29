// Copyright Epic Games, Inc. All Rights Reserved.

#include "DataStores/FortDataStore_AudioComponentParameters.h"

void UFortDataStore_AudioComponentParameters::SetParameters(FName ParameterGroupName, const TArray<FFortBasicAudioParam>& Params)
{
	FFortBasicAudioParamList& ParameterGroup = NamedParameterGroupMap.FindOrAdd(ParameterGroupName);
	ParameterGroup.Params.Reserve(ParameterGroup.Params.Num() + Params.Num());

	for (const FFortBasicAudioParam& Param : Params)
	{
		if (FFortBasicAudioParam* ExistingParam = ParameterGroup.Params.FindByPredicate([&Param](const FFortBasicAudioParam& Entry) { return Entry.Name == Param.Name; }))
		{
			ExistingParam->Value = Param.Value;
		}
		else
		{
			ParameterGroup.Params.Add(Param);
		}
	}
}
