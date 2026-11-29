// Copyright Epic Games, Inc. All Rights Reserved.

#include "Athena/FortPlaylistAthenaHelper.h"
#include "Athena/FortPlaylistAthena.h"
#include "FortGameplayEventMessageTags.h"
#include "FortTypes.h"
#include "Online/FortRuntimeOptions.h"

static TArray<FName> VKPlayPlaylistNames;

static bool PlaylistHasTag(const UFortPlaylistAthena* Playlist, const FGameplayTag& Tag)
{
	return Playlist->GameplayTagContainer.HasTag(Tag);
}

bool UFortPlaylistAthenaHelper::CanExperienceSettingsBeDeleted(const UFortPlaylistAthena* Playlist)
{
	return Playlist && IsVKEditPlaylist(Playlist->PlaylistName);
}

float UFortPlaylistAthenaHelper::GetEndGameReturnToMatchmakingOriginDelay(const UFortPlaylistAthena* Playlist)
{
	if (Playlist && UFortRuntimeOptions::GetRuntimeOptions()->AllowInGameMatchmakingOnPlaylist(Playlist) && Playlist->bAllowReturnToMatchmakingOriginOnMatchEnd)
	{
		return 60.0f;
	}
	return 0.0f;
}

EFortPlaylistType UFortPlaylistAthenaHelper::GetPlaylistType(const UFortPlaylistAthena* Playlist)
{
	if (!Playlist)
	{
		return EFortPlaylistType::Default;
	}
	if (PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative_LTM))
	{
		return EFortPlaylistType::Creative_LTM;
	}
	if (PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative) && Playlist->bEnableCreativeMode)
	{
		return EFortPlaylistType::Creative;
	}
	if (PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playground))
	{
		return EFortPlaylistType::Playground;
	}
	return EFortPlaylistType::Default;
}

bool UFortPlaylistAthenaHelper::HasCreativeTag(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative);
}

bool UFortPlaylistAthenaHelper::HasTag(const UFortPlaylistAthena* Playlist, const FGameplayTag& InTag)
{
	return Playlist && PlaylistHasTag(Playlist, InTag);
}

bool UFortPlaylistAthenaHelper::IsAnyCreativePlaylist(const UFortPlaylistAthena* Playlist)
{
	static const TArray<FGameplayTag> CreativeTags = {
		FFortGameplayEventMessageTags::Get().Athena_Playground,
		FFortGameplayEventMessageTags::Get().Athena_Creative_LTM,
		FFortGameplayEventMessageTags::Get().Athena_Creative,
		FFortGameplayEventMessageTags::Get().Athena_Creative_MM
	};
	if (!Playlist)
	{
		return false;
	}
	if (Playlist->bEnableCreativeMode)
	{
		return true;
	}
	for (const FGameplayTag& Tag : CreativeTags)
	{
		if (PlaylistHasTag(Playlist, Tag))
		{
			return true;
		}
	}
	return false;
}

bool UFortPlaylistAthenaHelper::IsArnoldGameplayPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playlist_Arnold_Gameplay);
}

bool UFortPlaylistAthenaHelper::IsArnoldLobbyPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playlist_Arnold_Lobby);
}

bool UFortPlaylistAthenaHelper::IsArnoldPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playlist_Arnold);
}

bool UFortPlaylistAthenaHelper::IsCreativeLTMPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative_LTM);
}

bool UFortPlaylistAthenaHelper::IsCreativeMMPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative_MM);
}

bool UFortPlaylistAthenaHelper::IsCreativeModePlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative) && Playlist->bEnableCreativeMode;
}

bool UFortPlaylistAthenaHelper::IsCreativeRoyalePlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playlist_CreativeRoyale);
}

bool UFortPlaylistAthenaHelper::IsCreativeUtilitySpawningAllowedPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative_UtilitySpawning);
}

bool UFortPlaylistAthenaHelper::IsExperiencePlayOnly(const UFortPlaylistAthena* Playlist)
{
	return Playlist && (PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative_LTM) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_Experience_PlayOnly) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_UGC_Play));
}

bool UFortPlaylistAthenaHelper::IsExperienceUGCCore(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_UGC_Core);
}

bool UFortPlaylistAthenaHelper::IsGamePhaseNotificationSkipped(const UFortPlaylistAthena* Playlist, EAthenaGamePhaseStep GamePhaseToSkip)
{
	return Playlist && Playlist->SkippedGamePhaseNotification.Contains(GamePhaseToSkip);
}

bool UFortPlaylistAthenaHelper::IsGuidedTutorialPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_GuidedTutorial);
}

bool UFortPlaylistAthenaHelper::IsLargePreviewDisabledOnMobile(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Mobile_DisableLargePreviews);
}

bool UFortPlaylistAthenaHelper::IsNoBuildBRPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playlist_NoBuildBR);
}

bool UFortPlaylistAthenaHelper::IsPapayaPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playlist_Papaya);
}

bool UFortPlaylistAthenaHelper::IsPlayerTriggeredRespawnAllowed(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_AllowPlayerTriggeredRespawn);
}

bool UFortPlaylistAthenaHelper::IsPlaygroundModePlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playground);
}

bool UFortPlaylistAthenaHelper::IsSpatialGameplayExperience(const UFortPlaylistAthena* Playlist)
{
	if (!Playlist || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_GuidedTutorial))
	{
		return false;
	}
	return PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playground) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative_LTM) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_Experience_PlayOnly) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_UGC_Play);
}

bool UFortPlaylistAthenaHelper::IsUGCCreatePlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_UGC_Create);
}

bool UFortPlaylistAthenaHelper::IsVKEditPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && IsVKEditPlaylist(Playlist->PlaylistName);
}

bool UFortPlaylistAthenaHelper::IsVKEditPlaylist(const FName& PlaylistName)
{
	static const FName VKEditName(TEXT("Playlist_VK_Edit"));
	const bool bIsVKEdit = PlaylistName == VKEditName;
	static const FName VKEditEditorOnlyName(TEXT("Playlist_VK_Edit_EditorOnly"));
	return bIsVKEdit || PlaylistName == VKEditEditorOnlyName;
}

bool UFortPlaylistAthenaHelper::IsVKPlayPlaylist(const UFortPlaylistAthena* Playlist)
{
	return Playlist && IsVKPlayPlaylist(Playlist->PlaylistName);
}

bool UFortPlaylistAthenaHelper::IsVKPlayPlaylist(const FName& PlaylistName)
{
	static const FName VKPlayName(TEXT("Playlist_VK_Play"));
	return PlaylistName == VKPlayName || VKPlayPlaylistNames.Contains(PlaylistName);
}

bool UFortPlaylistAthenaHelper::NeedsToDownloadAdditionalContentBeforeJoin(const UFortPlaylistAthena* Playlist)
{
	return Playlist && Playlist->GameFeaturePluginToActivateUntilDownloadedContentIsPresent.IsEmpty();
}

bool UFortPlaylistAthenaHelper::RequiresAdditionalContent(const UFortPlaylistAthena* Playlist)
{
	return Playlist && !Playlist->GameFeaturePluginToActivateUntilDownloadedContentIsPresent.IsEmpty();
}

bool UFortPlaylistAthenaHelper::ShouldBlockQuestProgressReport(const UFortPlaylistAthena* Playlist)
{
	return Playlist && PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_BlockQuestProgressReport);
}

bool UFortPlaylistAthenaHelper::ShouldEnterSpawningStartup(const UFortPlaylistAthena* Playlist)
{
	return Playlist && Playlist->bEnableSpawningStartup;
}

bool UFortPlaylistAthenaHelper::ShouldErrorOnAdditionalContentFailure(const UFortPlaylistAthena* Playlist)
{
	return Playlist && Playlist->bShouldErrorOnAdditionalContentFailure;
}

bool UFortPlaylistAthenaHelper::ShouldReturnToMatchmakingOriginOnMatchEnd(const UFortPlaylistAthena* Playlist)
{
	return Playlist && UFortRuntimeOptions::GetRuntimeOptions()->AllowInGameMatchmakingOnPlaylist(Playlist) && Playlist->bAllowReturnToMatchmakingOriginOnMatchEnd;
}

bool UFortPlaylistAthenaHelper::ShouldSpawnCreativeManagers(const UFortPlaylistAthena* Playlist)
{
	if (!Playlist || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_GuidedTutorial))
	{
		return false;
	}
	return PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Creative) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Athena_Playground) || PlaylistHasTag(Playlist, FFortGameplayEventMessageTags::Get().Playlist_Init_CreativeManagers);
}
