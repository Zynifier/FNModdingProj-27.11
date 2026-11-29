// Copyright Epic Games, Inc. All Rights Reserved.

#include "PlayspaceUsers.h"

bool FPlayspaceUserList::FindUser(const FUniqueNetIdRepl& UserId, FPlayspaceUser& OutUser) const
{
	if (!UserId.IsValid())
	{
		return false;
	}

	const int32 UserIndex = PlayspaceUsers.IndexOfByPredicate([&UserId](const FPlayspaceUser& PlayspaceUser)
	{
		return PlayspaceUser.UserId == UserId;
	});

	if (PlayspaceUsers.IsValidIndex(UserIndex))
	{
		OutUser = PlayspaceUsers[UserIndex];
		return true;
	}

	return false;
}
