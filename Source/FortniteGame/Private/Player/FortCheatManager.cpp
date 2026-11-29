// Copyright Epic Games, Inc. All Rights Reserved.

#include "Player/FortCheatManager.h"
#include "Components/FortTimeOfDayWeatherComponent.h"
#include "FortKismetLibrary.h"
#include "FortTimeOfDayManagerInterface.h"
#include "Player/FortPlayerController.h"

void UFortCheatManager::AcceptEULA()
{
}

void UFortCheatManager::AddAllScores(int32 Amount)
{
}

void UFortCheatManager::AddBuildingScore(int32 Amount)
{
}

void UFortCheatManager::AddCombatScore(int32 Amount)
{
}

void UFortCheatManager::AddDebugEncounterTag(FName Tag)
{
}

void UFortCheatManager::AddDebugSpawnAIGroupTag(FName Tag)
{
}

void UFortCheatManager::AddFavoriteIsland(const FOnlineLinkId& IslandLinkId)
{
}

void UFortCheatManager::AddKillFeedMessage()
{
}

void UFortCheatManager::AddUtilityScore(int32 Amount)
{
}

void UFortCheatManager::AddWeaponModToCurrentWeapon(const FString& WeaponModName, bool bIsDynamic)
{
}

void UFortCheatManager::AdvanceAllMinigameStates()
{
}

void UFortCheatManager::AllowRespawn()
{
}

void UFortCheatManager::ApplyGameplayModifier(const FString& ModifierName)
{
}

bool UFortCheatManager::AreContextMenusEnabled(const APlayerController* PC)
{
	return false;
}

void UFortCheatManager::AthenaEmote(const FString& EmoteName)
{
}

void UFortCheatManager::AthenaEndlessGame()
{
}

void UFortCheatManager::AthenaForceVictory(bool bVictory)
{
}

void UFortCheatManager::AthenaForceVictory_Delayed(bool bVictory, float DelayTime)
{
}

void UFortCheatManager::AthenaGiveScoreTo(int32 PlayerStateIdx, int32 Score)
{
}

void UFortCheatManager::BackpackSetSize(int32 Size)
{
}

void UFortCheatManager::Badass()
{
}

void UFortCheatManager::BattleLabForceSave()
{
}

void UFortCheatManager::BattleLabResetSave()
{
}

void UFortCheatManager::BattleLabSetInstanceLimiting(bool bEnable)
{
}

void UFortCheatManager::BeautyMode()
{
}

void UFortCheatManager::BotFillUp(int32 Amount)
{
}

void UFortCheatManager::BotPOIToggleDebugMiniMap()
{
}

void UFortCheatManager::BotSpectate(const FString& BotCommand)
{
}

void UFortCheatManager::BotStartDogpile()
{
}

void UFortCheatManager::BotStopDogpile()
{
}

void UFortCheatManager::BotToggleDebugMiniMap()
{
}

void UFortCheatManager::BounceContainer()
{
}

void UFortCheatManager::BringDownWall()
{
}

void UFortCheatManager::BuildFree()
{
}

void UFortCheatManager::BuildWith(const FString& ResourceTypeAndOrLevel)
{
}

void UFortCheatManager::CanExitWorld(bool bValue)
{
}

void UFortCheatManager::CaptureTeamToggleInput()
{
}

void UFortCheatManager::ChangeBotModule(const FString& PilotCategory, const FString& NewModule, bool bResetNow)
{
}

void UFortCheatManager::ChangeTeam(uint8 NewTeamNum)
{
}

void UFortCheatManager::CheatMountExitVan()
{
}

void UFortCheatManager::ClaimPortal()
{
}

void UFortCheatManager::ClearAgeRatingIDOverride()
{
}

void UFortCheatManager::ClearAllForcedAthenaCosmeticItem()
{
}

void UFortCheatManager::ClearDebugEncounterTags()
{
}

void UFortCheatManager::ClearDebugSpawnAIGroupTags()
{
}

void UFortCheatManager::ClearEncounterSimulatedNumberOfPlayers()
{
}

void UFortCheatManager::ClearEncounterSpawnPointsCap()
{
}

void UFortCheatManager::ClearEncounterSpawnPointsCurve()
{
}

void UFortCheatManager::ClearFortVolume()
{
}

void UFortCheatManager::ClearMapFog()
{
}

void UFortCheatManager::ClearRespawnTimer()
{
}

void UFortCheatManager::ClearScriptedPawnVariantChannels()
{
}

void UFortCheatManager::Collection_CollectAllFishVariants(float Length)
{
}

void UFortCheatManager::Collection_CollectAllNpcVariants()
{
}

void UFortCheatManager::Collection_CollectALoadOfFish()
{
}

void UFortCheatManager::Collection_CollectFish(const FString& ExactVariantOrSpeciesCategory, float Length)
{
}

void UFortCheatManager::Collection_CollectNextFishVariant(float Length)
{
}

void UFortCheatManager::Collection_CollectNpc(const FString& TagMatch)
{
}

void UFortCheatManager::Collection_CollectNpcAllLocations(const FString& TagMatch)
{
}

void UFortCheatManager::Collection_CollectNpcIndex(int32 IndexInCollection)
{
}

void UFortCheatManager::Collection_FakeMatchEnd()
{
}

void UFortCheatManager::Collection_FlushPending()
{
}

void UFortCheatManager::Collection_MarkAllFishSeen()
{
}

void UFortCheatManager::Collection_MarkOneFishSeen(const FString& ExactVariantOrSpeciesCategory)
{
}

void UFortCheatManager::Collection_NpcBulkUpdateCollections(const FString& TagMatch)
{
}

void UFortCheatManager::Collection_QueryCharacterFriends()
{
}

void UFortCheatManager::Collection_QueryFishyFriends()
{
}

void UFortCheatManager::Collection_ShowFishCompletion()
{
}

void UFortCheatManager::Collection_ShowFishCount()
{
}

void UFortCheatManager::Collection_ShowNpcCount()
{
}

void UFortCheatManager::CommunityVotingRefreshVotingState()
{
}

void UFortCheatManager::ConstructTileWorld(int32 MaxTiles, int32 X, int32 Y)
{
}

void UFortCheatManager::CopyPhysicsObjectNameUnderReticle()
{
}

void UFortCheatManager::CopyPhysicsObjectsNamesInRadius(float QueryRadiusInMeter, bool bHighlightPhysicsObjects)
{
}

void UFortCheatManager::CountPlayerBuiltBuildingActors()
{
}

void UFortCheatManager::CraftFree()
{
}

void UFortCheatManager::CreateProfileGoCollectionForCreativeIslands(int32 GridStepsX, int32 GridStepsY, int32 RotationSteps, int32 Quad)
{
}

void UFortCheatManager::CreateProfileGoCollectionForSublevels(const FString& SublevelSearchString, int32 GridStepsX, int32 GridStepsY, int32 RotationSteps, int32 Quad)
{
}

void UFortCheatManager::Crucible_SetWhitelisted(EFortCrucibleWhitelistLevel WhitelistLevel)
{
}

void UFortCheatManager::CycleCurrentEncounterToDebug()
{
}

void UFortCheatManager::CycleDebugAbilitySystem()
{
}

void UFortCheatManager::CycleEncounterEQSQueryToDebug()
{
}

void UFortCheatManager::CycleTheaterDisplayed()
{
}

void UFortCheatManager::DBNO()
{
}

void UFortCheatManager::DebugAbilityTags()
{
}

void UFortCheatManager::DebugAthenaSupplyDropLocations(const FString& SupplyDropInfoName, const bool bShouldCenterGroundCheckAtFoundLocation, const float Radius, const bool bAvoidWater, const bool bAvoidUnwalkableTerrain, const int32 NumTests, const float LifeTime)
{
}

void UFortCheatManager::DebugAttribute(FString& Attribute)
{
}

void UFortCheatManager::DebugAttributeClear()
{
}

void UFortCheatManager::DebugAttributeModifiers()
{
}

void UFortCheatManager::DebugBuildingDetection()
{
}

void UFortCheatManager::DebugBuildingGroups()
{
}

void UFortCheatManager::DebugForceEnsure()
{
}

void UFortCheatManager::DebugHideLoadingScreen()
{
}

void UFortCheatManager::DebugHotSpots()
{
}

void UFortCheatManager::DebugKickPlayerDueToInactivity()
{
}

void UFortCheatManager::DebugLoadingScreen(const FString& MissionGen, bool bShowBullets)
{
}

void UFortCheatManager::DebugNativeActions()
{
}

void UFortCheatManager::DebugPhysicsObjects()
{
}

void UFortCheatManager::DebugSoundLibrariesSelf()
{
}

void UFortCheatManager::DebugSoundLibrariesTarget()
{
}

void UFortCheatManager::DebugStructuralSupport()
{
}

void UFortCheatManager::DebugTargetTags()
{
}

void UFortCheatManager::DebugThisAI()
{
}

void UFortCheatManager::DebugTraceSurfaceType()
{
}

void UFortCheatManager::DebugUseDedicatedServer(bool bUse)
{
}

void UFortCheatManager::DeleteAllTrackedActors()
{
}

void UFortCheatManager::DeleteTrackedActor(const FString& TrackedPawnName)
{
}

void UFortCheatManager::DestroyAllPickups()
{
}

void UFortCheatManager::DestroyAllReplaySpotLights()
{
}

void UFortCheatManager::DestroyAllScriptedPawns()
{
}

void UFortCheatManager::DestroyReplaySpotLight()
{
}

void UFortCheatManager::DisableAI()
{
}

void UFortCheatManager::DisableAllParticleComponents()
{
}

void UFortCheatManager::DisableAllReplaySpotLights()
{
}

void UFortCheatManager::DisableReplaySpotLight()
{
}

void UFortCheatManager::DisableWeatherEvents()
{
}

void UFortCheatManager::DiscardAILogging()
{
}

void UFortCheatManager::DoAnalyticsAthenaPlayerEndPhaseReportOnServer()
{
}

void UFortCheatManager::DoDAddIslandDependency(const FString& LinkCode)
{
}

void UFortCheatManager::DumpActiveGameplayEffects()
{
}

void UFortCheatManager::DumpGameStats(const FString& FilterName)
{
}

void UFortCheatManager::DumpInventory()
{
}

void UFortCheatManager::DumpMatchAnalytics()
{
}

void UFortCheatManager::DumpQuickbarItemTags()
{
}

void UFortCheatManager::DumpServerAIProfilingReport()
{
}

void UFortCheatManager::DumpTechAnimSettings()
{
}

void UFortCheatManager::DuplicateReplaySpotLight()
{
}

void UFortCheatManager::EnableAllReplaySpotLights()
{
}

void UFortCheatManager::EnableFixedTimeStep(int32 AsIfItWasFPS)
{
}

void UFortCheatManager::EnableNewCustomizationPanel(bool bEnable)
{
}

void UFortCheatManager::EnableReplaySpotLight()
{
}

void UFortCheatManager::EnableServerAIProfiling(const bool bEnable)
{
}

void UFortCheatManager::EnableServerAIProfilingVerbose(const bool bEnable)
{
}

void UFortCheatManager::EnableSubtitles(bool bEnable)
{
}

void UFortCheatManager::EnableWeatherEvents()
{
}

void UFortCheatManager::EncounterCurrentUtilities()
{
}

void UFortCheatManager::EncounterInitialUtilities()
{
}

void UFortCheatManager::EncounterSetDifficultyLevel(float NewDifficulty)
{
}

void UFortCheatManager::EncounterSpawnProbabilities()
{
}

void UFortCheatManager::EncounterTopUtilityPercentages()
{
}

void UFortCheatManager::EndLiveStreamingWindow()
{
}

void UFortCheatManager::EnduranceDebug(bool Value)
{
}

void UFortCheatManager::EnvPain(float Amount)
{
}

void UFortCheatManager::EventsRefreshPlayer()
{
}

void UFortCheatManager::ExtAuthReset(bool bWipeDeviceAccountInfo)
{
}

void UFortCheatManager::FakeDownHighlight()
{
}

void UFortCheatManager::FakeKillHighlight()
{
}

void UFortCheatManager::FfToTimeOfDay(float FastForwardTime, float FastForwardSpeed)
{
}

void UFortCheatManager::ForceAILODs(EFortAILODLevel inForcedAILODValue)
{
}

void UFortCheatManager::ForceAthenaCosmeticItem(const FString& TemplateId)
{
}

void UFortCheatManager::ForceAthenaCosmeticItemAllPlayers(const FString& TemplateId)
{
}

void UFortCheatManager::ForceAthenaCosmeticItemAllPlayersAndBots(const FString& TemplateId)
{
}

void UFortCheatManager::ForceAthenaCosmeticItemAllPlayersAndBotsCIDList()
{
}

void UFortCheatManager::ForceAthenaCosmeticItemInSlot(const FString& TemplateId, EAthenaCustomizationCategory Slot, int32 SlotIndex)
{
}

void UFortCheatManager::ForceByPassNavMeshForAISpawning(bool bInValue)
{
}

void UFortCheatManager::ForceExternalRichPresenceUpdate()
{
}

void UFortCheatManager::ForceMatchInputFilter(EFortInputFilterLevel InputFilter)
{
}

void UFortCheatManager::ForcePersonalInputFilter(EFortInputFilterLevel InputFilter)
{
}

void UFortCheatManager::ForcePlayerToAssembledMeshSchema(const FString& AssembledMeshSchemaName)
{
}

void UFortCheatManager::ForceResetLaunchHelper()
{
}

void UFortCheatManager::ForceReviveFromDBNO()
{
}

void UFortCheatManager::ForceServerShutdown(int32 ExitCode)
{
}

void UFortCheatManager::FortniteForceCharLOD(int32 LOD)
{
}

void UFortCheatManager::FortVolumeAsyncTest()
{
}

void UFortCheatManager::FortVolumeResetTest()
{
}

void UFortCheatManager::GenerateMockMatchReport()
{
}

void UFortCheatManager::GeneratePolysInPathingRange(float MaxDistance, float MinDistance)
{
}

void UFortCheatManager::GenerateTravelLogEntries(int32 Count)
{
}

void UFortCheatManager::GetAllReplStats()
{
}

void UFortCheatManager::GetDiscoveryCreatorPage(const FString& InUserId)
{
}

void UFortCheatManager::GetFishingEconomyForCurrentLure(int32 NumFishToCatch, bool bWantExplosion)
{
}

void UFortCheatManager::GetGameStat(const FString& StatName)
{
}

void UFortCheatManager::GetPoiInfoForPlayer()
{
}

void UFortCheatManager::GetPoiVolumeData()
{
}

void UFortCheatManager::GetReplStat(EFortReplicatedStat::Type Stat)
{
}

void UFortCheatManager::GetWTFRotations()
{
}

void UFortCheatManager::GiveAllConsumables(int32 NumItems)
{
}

void UFortCheatManager::GiveAllIngredients(int32 NumIngredients)
{
}

void UFortCheatManager::GiveAllMelee()
{
}

void UFortCheatManager::GiveAllPistols()
{
}

void UFortCheatManager::GiveAllRifles()
{
}

void UFortCheatManager::GiveAllShotguns()
{
}

void UFortCheatManager::GiveAllTraps(int32 NumItems)
{
}

void UFortCheatManager::GiveAllWeapons()
{
}

void UFortCheatManager::GiveAmmo(const FString& AmmoNameAndAmmount)
{
}

void UFortCheatManager::GiveApolloLoadout()
{
}

void UFortCheatManager::GiveAthenaAmmo()
{
}

void UFortCheatManager::GiveAthenaConsumables()
{
}

void UFortCheatManager::GiveAthenaCosmeticPassWeapons()
{
}

void UFortCheatManager::GiveAthenaFullKit()
{
}

void UFortCheatManager::GiveAthenaGadget(const FString& GadgetName, int32 ItemLevel)
{
}

void UFortCheatManager::GiveAthenaGadgets(const FString& GadgetName, int32 Quantity, int32 ItemLevel)
{
}

void UFortCheatManager::GiveAthenaLoadout()
{
}

void UFortCheatManager::GiveAthenaTraps()
{
}

void UFortCheatManager::GiveAthenaWeapons()
{
}

void UFortCheatManager::GiveBars(int32 Amount)
{
}

void UFortCheatManager::GiveBotGE(const FString& GEToApply, const FString& BotCommand)
{
}

void UFortCheatManager::GiveConsumable(const FString& ConsumableName, int32 RequestedLevel, int32 Count)
{
}

void UFortCheatManager::GiveGadget(const FString& GadgetName, int32 ItemLevel)
{
}

void UFortCheatManager::GiveGadgets(const FString& GadgetName, int32 Quantity, int32 ItemLevel)
{
}

void UFortCheatManager::GiveGlobalCurrency(int32 Amount)
{
}

void UFortCheatManager::GiveGold(int32 Amount)
{
}

void UFortCheatManager::GiveGoodWeapons()
{
}

void UFortCheatManager::GiveMetal(int32 Amount)
{
}

void UFortCheatManager::GiveMultiItem(const FString& MultiItemName, int32 RequestedLevel, int32 Count)
{
}

void UFortCheatManager::GivePerk(const FString& PerkName)
{
}

void UFortCheatManager::GivePerkRerolls(int32 NumOfRolls)
{
}

void UFortCheatManager::GivePickaxe(const FString& PickName)
{
}

void UFortCheatManager::GiveResources(int32 Amount)
{
}

void UFortCheatManager::GiveSpecificItem(const FString& ItemPath, int32 ItemAmount, int32 ItemLevel)
{
}

void UFortCheatManager::GiveSpecificItemToPlayerBots(const FString& ItemPath, const int32 ItemAmount, const int32 ItemLevel, const bool bResetInventory)
{
}

void UFortCheatManager::GiveStone(int32 Amount)
{
}

void UFortCheatManager::GiveTrap(const FString& TrapName, int32 RequestedLevel, int32 NumTrapsToGive)
{
}

void UFortCheatManager::GiveWeapon(const FString& WeaponName, int32 RequestedLevel, int32 Count)
{
}

void UFortCheatManager::GiveWeapons(FName Tag)
{
}

void UFortCheatManager::GiveWeaponToPlayerBots(const FString WeaponName, const int32 Count, const bool bResetInventory)
{
}

void UFortCheatManager::GiveWeaponToScriptedPawn(const FString& WeaponName)
{
}

void UFortCheatManager::GiveWood(int32 Amount)
{
}

void UFortCheatManager::GiveWorldItem(const FString& ItemName, int32 ItemLevel)
{
}

void UFortCheatManager::GoFast(float NewSpeed)
{
}

void UFortCheatManager::GPadV2_ToggleDebugDraw()
{
}

void UFortCheatManager::GrantGameplayTag(FName Tag)
{
}

void UFortCheatManager::HideGameplayCaptureUI()
{
}

void UFortCheatManager::HideHUDElement(FGameplayTag HUDElementTag)
{
}

void UFortCheatManager::InGameMapSetActorBoundaries(float ZA, float ZB)
{
}

void UFortCheatManager::InGameMapSetCaptureLocation(float X, float Y, float Z)
{
}

void UFortCheatManager::Island_Create(const FString& NewIslandTemplateId)
{
}

void UFortCheatManager::Island_Destroy(const FString& Island_ItemId)
{
}

void UFortCheatManager::Island_MMS(const FOnlineLinkId& IslandCode, FName TargetPlaylistName)
{
}

void UFortCheatManager::JoinFriendGame(const FString& FriendId)
{
}

void UFortCheatManager::JoinFriendGameAsSpectator(const FString& FriendDisplayName)
{
}

void UFortCheatManager::KillBots(bool bKillPlayers, bool bKillBots, uint8 TeamIndex)
{
}

void UFortCheatManager::KillPawns(TSubclassOf<AFortPawn> aClass)
{
}

void UFortCheatManager::KillSkyCap()
{
}

void UFortCheatManager::LaunchData_ForceResetHelper()
{
}

void UFortCheatManager::LaunchData_JoinSession(const FString& SessionId)
{
}

void UFortCheatManager::LaunchData_LaunchLinkCode(const FString& LinkCode)
{
}

void UFortCheatManager::ListActiveEncounters()
{
}

void UFortCheatManager::ListAIUtilities()
{
}

void UFortCheatManager::ListAllFavoriteIslands()
{
}

void UFortCheatManager::ListAmmo()
{
}

void UFortCheatManager::ListAthenaEmotes()
{
}

void UFortCheatManager::ListAthenaGadgets() const
{
}

void UFortCheatManager::ListBuildingProps(const FString& PropName)
{
}

void UFortCheatManager::ListCheats()
{
}

void UFortCheatManager::ListConsumables() const
{
}

void UFortCheatManager::ListEmotes()
{
}

void UFortCheatManager::ListGadgets() const
{
}

void UFortCheatManager::ListMultiItems() const
{
}

void UFortCheatManager::ListPlayerIDs()
{
}

void UFortCheatManager::ListSpawnGroups()
{
}

void UFortCheatManager::ListSupplyDrops()
{
}

void UFortCheatManager::ListTraps() const
{
}

void UFortCheatManager::ListWeapons() const
{
}

void UFortCheatManager::LiveStreamingSelectedViewers(TArray<FString> Names)
{
}

void UFortCheatManager::LoadAndActivateGameFeaturePlugin(const FString& GameFeaturePluginURL)
{
}

void UFortCheatManager::LoadAndActivateGameFeaturePluginViaFeatureName(const FString& GameFeatureName)
{
}

void UFortCheatManager::LoadCreativePlotFromLink(const FOnlineLinkId& LinkId)
{
}

void UFortCheatManager::LoadReplaySpotLights(const FString& SaveName, bool bReplaceAllLights)
{
}

void UFortCheatManager::LockDebugCamera()
{
}

void UFortCheatManager::LogAllMinigameComponents()
{
}

void UFortCheatManager::LogAllReplaySpotLights()
{
}

void UFortCheatManager::LogAssetClassCost(const FString& AssetPath)
{
}

void UFortCheatManager::LogItemQuantityForTemplate(const FString& TemplateId)
{
}

void UFortCheatManager::LogSelectedActorCost()
{
}

void UFortCheatManager::LogTargetDebugString()
{
}

void UFortCheatManager::MakeAIsGod()
{
}

void UFortCheatManager::MakeBuildingActorsGod()
{
}

void UFortCheatManager::MakeGods(TSubclassOf<AFortPawn> aClass)
{
}

void UFortCheatManager::MarkPlayerBots(const bool bMark, const float Radius)
{
}

void UFortCheatManager::MassSuicide()
{
}

void UFortCheatManager::McpApplyStash(const FString& StashName)
{
}

void UFortCheatManager::McpCheat() const
{
}

void UFortCheatManager::McpCheatAthena() const
{
}

void UFortCheatManager::McpCheatCampaign() const
{
}

void UFortCheatManager::McpEarnScore(int32 ScoreAmount)
{
}

void UFortCheatManager::McpForceHttpFailRate(float Factor)
{
}

void UFortCheatManager::McpGetCurrencyAmount()
{
}

void UFortCheatManager::McpGetPrivacySettings()
{
}

void UFortCheatManager::McpGetUnredeemedCodes()
{
}

void UFortCheatManager::McpGetVersion()
{
}

void UFortCheatManager::McpGrantItem(const FString& TemplateId, int32 Count)
{
}

void UFortCheatManager::McpGrantItemsFromClipboard()
{
}

void UFortCheatManager::McpHostGetPlayers()
{
}

void UFortCheatManager::McpIssueCodeToken(const FString& TokenId)
{
}

void UFortCheatManager::McpJoinFromPartyInviteToken(const FString& Token, bool bIsFromInvite)
{
}

void UFortCheatManager::McpLogout()
{
}

void UFortCheatManager::McpPrintFriendInviteToken(const FString& FriendName, bool OnlyPrintIfJoinable)
{
}

void UFortCheatManager::McpPrintPartyInviteToken(bool OnlyPrintIfJoinable)
{
}

void UFortCheatManager::McpRedeemPurchases()
{
}

void UFortCheatManager::McpRedeemPurchasesWithParams(const FString& RefreshTypeStr, bool bForceRefreshOfflineAuth)
{
}

void UFortCheatManager::McpRefreshCatalog()
{
}

void UFortCheatManager::McpRefreshProfile()
{
}

void UFortCheatManager::McpTestFriendCodes(const FString& TokenId)
{
}

void UFortCheatManager::McpTestFriendCodes_OnQueryUnredeemedFriendCodes(bool bSuccess, const TArray<FFriendCode>& FriendCodes)
{
}

void UFortCheatManager::McpTestGetClientFeatureKeys()
{
}

void UFortCheatManager::McpTestVerifyProfileToken()
{
}

void UFortCheatManager::MMS(const FString& Command)
{
}

void UFortCheatManager::ModItemDurability(float InValue)
{
}

void UFortCheatManager::OpenAllContainersAndWriteLootEconomy()
{
}

void UFortCheatManager::Pain(float Amount)
{
}

void UFortCheatManager::PerfMemStatMonitor(const FString& ToggleState)
{
}

void UFortCheatManager::PilotReplaySpotLight()
{
}

void UFortCheatManager::PlayAthenaEmoteOnScriptedPawn(const FString& EmoteName)
{
}

void UFortCheatManager::PopLockedLoadingState()
{
}

void UFortCheatManager::PreviewSkinWeightProfile(int32 State)
{
}

void UFortCheatManager::PrintCurveTable(const FString& CurveTable)
{
}

void UFortCheatManager::PrintCurveTableRow(const FString& CurveTable, const FString& RowName)
{
}

void UFortCheatManager::PrintScriptedActionManagerState()
{
}

void UFortCheatManager::PrintShotReport()
{
}

void UFortCheatManager::PrintTileWorld()
{
}

void UFortCheatManager::PrintValidWeaponMods()
{
}

void UFortCheatManager::PrintWeaponModsOnCurrentWeapon()
{
}

void UFortCheatManager::ProjectEdit_UpdateContent(const FString& ProjectId)
{
}

void UFortCheatManager::PushLockedLoadingState(int32 LoadingState)
{
}

void UFortCheatManager::QueryHighlightCount()
{
}

void UFortCheatManager::ReadLevelSaveComponentsFromDisk()
{
}

void UFortCheatManager::ReadSharedPersistenceValue()
{
}

void UFortCheatManager::ReAimReplaySpotLight()
{
}

void UFortCheatManager::RedoHuskSpecialEventModifiers(float TargetRate)
{
}

void UFortCheatManager::RefreshAllCalendars()
{
}

void UFortCheatManager::RefreshCMS()
{
}

void UFortCheatManager::RefreshTheaters()
{
}

void UFortCheatManager::RefreshTournamentManager()
{
}

void UFortCheatManager::ReInitHUD()
{
}

void UFortCheatManager::ReleaseAIPawn()
{
}

void UFortCheatManager::ReleasePortal()
{
}

void UFortCheatManager::ReleaseScriptedPawn()
{
}

void UFortCheatManager::ReloadLevelStream()
{
}

void UFortCheatManager::ReloadUI()
{
}

void UFortCheatManager::ReloadUMG()
{
}

void UFortCheatManager::RemoveBars(int32 Amount)
{
}

void UFortCheatManager::RemoveDebugEncounterTag(FName Tag)
{
}

void UFortCheatManager::RemoveDebugSpawnAIGroupTag(FName Tag)
{
}

void UFortCheatManager::RemoveFavoriteIsland(const FOnlineLinkId& IslandLinkId)
{
}

void UFortCheatManager::RemoveGameplayModifier(const FString& ModifierName)
{
}

void UFortCheatManager::RemoveGlobalCurrency(int32 Amount)
{
}

void UFortCheatManager::RemoveGrantedGameplayTag(FName Tag)
{
}

void UFortCheatManager::RemoveWeaponModFromCurrentWeapon(const FString& WeaponModName)
{
}

void UFortCheatManager::RemoveWeaponModFromCurrentWeaponAtSlot(int32 Index)
{
}

void UFortCheatManager::RemoveZiplines(const bool bRemoveZiplinesOn)
{
}

void UFortCheatManager::RepeatKillAuto(float DelayBetweenKillAll)
{
}

void UFortCheatManager::ReplayLastPerfTest(const FString& Params)
{
}

void UFortCheatManager::RepositionAllPlayersAndStorm(float X, float Y, float Z, float Pitch, float Yaw, float Roll)
{
}

void UFortCheatManager::RequestFullNavigationUpdate()
{
}

void UFortCheatManager::RequestNextCarouselOffer()
{
}

void UFortCheatManager::ReRandomizeTiles()
{
}

void UFortCheatManager::ResetEncounterWave()
{
}

void UFortCheatManager::ResetForcedAthenaCosmeticItems()
{
}

void UFortCheatManager::ResetItemShopSeenOffers()
{
}

void UFortCheatManager::ResetMaxAITracking()
{
}

void UFortCheatManager::ResetWall()
{
}

void UFortCheatManager::RespawnPlayer()
{
}

void UFortCheatManager::RespawnPlayerServer()
{
}

void UFortCheatManager::RespawnPlayspacePlayer()
{
}

void UFortCheatManager::RestartMinigame()
{
}

void UFortCheatManager::ReviveFromDBNO()
{
}

void UFortCheatManager::RunAllSeasonCheats(const FString& seasonName)
{
}

void UFortCheatManager::RunPawnScriptLocally(const FString& ProfileName)
{
}

void UFortCheatManager::RunPerfMemCheatScript(bool bStartStatFiles)
{
}

void UFortCheatManager::SafeTeleport(float X, float Y, float Z, float Pitch, float Yaw, float Roll)
{
}

void UFortCheatManager::SaveReplaySpotLights(const FString& SaveName)
{
}

void UFortCheatManager::ScriptedPawnIntervalFiring(float TimeBetweenShots, int32 BurstAmount, float TimeBetweenBursts)
{
}

void UFortCheatManager::ScriptedPawnStopIntervalFiring()
{
}

void UFortCheatManager::ScriptedPawnToggleCrouch()
{
}

void UFortCheatManager::ScriptedPawnToggleFiringWithInfiniteAmmo()
{
}

void UFortCheatManager::SelectNextSpotLight()
{
}

void UFortCheatManager::SelectPrevSpotLight()
{
}

void UFortCheatManager::SelectSpotLightByNumber(uint32 Number)
{
}

void UFortCheatManager::SendRemoteBotCommand(const FString& CommandToSend)
{
}

void UFortCheatManager::SendTargetedRemoteBotCommand(const FString& TargetName, const FString& CommandToSend)
{
}

void UFortCheatManager::ServerStartProfiling()
{
}

void UFortCheatManager::ServerStopProfiling()
{
}

void UFortCheatManager::SetActionMappingEnabled(FName Action, bool bEnabled)
{
}

void UFortCheatManager::SetAgeRatingIDOverride(const FString& OverrideAgeRatingID)
{
}

void UFortCheatManager::SetAimMode(uint32 Mode)
{
}

void UFortCheatManager::SetAthenaHero(const FString& NewHeroName)
{
}

void UFortCheatManager::SetAthenaHeroOnScriptedPawn(const FString& NewHeroName)
{
}

void UFortCheatManager::SetBackpackOnScriptedPawn(const FString& NewBackpack)
{
}

void UFortCheatManager::SetBuildFree(const bool bNewValue)
{
}

void UFortCheatManager::SetCameraDistanceMultiplier(float XMultiplier, float YMultiplier, float ZMultiplier)
{
}

void UFortCheatManager::SetCameraFOVMultiplier(float Multiplier)
{
}

void UFortCheatManager::SetCameraPrototype(FName ProtoName)
{
}

void UFortCheatManager::SetCanBeDamagedOnTraceActor(bool bCanBeDamaged)
{
}

void UFortCheatManager::SetCanMeleeOneHitBuildings(const bool bEnabled)
{
}

void UFortCheatManager::SetCapturePercentage(float NewCapturePercentage)
{
}

void UFortCheatManager::SetCloudAltitude(float CloudAltitude)
{
}

void UFortCheatManager::SetConsole60FPSMode(bool bEnabled)
{
}

void UFortCheatManager::SetCrossplayPreference(int32 NewPreference)
{
}

void UFortCheatManager::SetCullValues(float MinCullObjectSize, float MinCullDistance, float MaxCullObjectSize, float MaxCullDistance)
{
}

void UFortCheatManager::SetCurrentEncounterToDebug(int32 EncounterIndex)
{
}

void UFortCheatManager::SetDayPhase(const FString& DayPhaseString)
{
}

void UFortCheatManager::SetDifficultyIncreaseRewardTier(int32 RewardTier)
{
}

void UFortCheatManager::SetEnableRenderCustomDepthOnAllPlayerPawns(bool bEnable)
{
}

void UFortCheatManager::SetEncounterDirections(TArray<TEnumAsByte<EFortEncounterDirection::Type>> Directions)
{
}

void UFortCheatManager::SetEncounterGraphsHistoryLength(int32 Seconds)
{
}

void UFortCheatManager::SetEncounterSimulatedNumberOfPlayers(int32 NumPlayers)
{
}

void UFortCheatManager::SetEncounterSpawnPointsCap(int32 SpawnPointsCap)
{
}

void UFortCheatManager::SetEncounterSpawnPointsCurve(const FString& CurveName)
{
}

void UFortCheatManager::SetEncounterTopUtilityPercentages(const FString& UtilitiesAndPercentages)
{
}

void UFortCheatManager::SetEventCalendarTime(const FString& TimeString)
{
}

void UFortCheatManager::SetEventsStyleOverride(const FString& StyleId)
{
}

void UFortCheatManager::SetFrameSyncMode(int32 Mode)
{
}

void UFortCheatManager::SetGameDifficultyOverride(float GameDifficultyOverrideValue)
{
}

void UFortCheatManager::SetGameStat(const FString& StatName, int32 Amount)
{
}

void UFortCheatManager::SetGlobalWind(float Magnitude, float HeadingDegrees)
{
}

void UFortCheatManager::SetHeadHealthPercent(float HealthPercent)
{
}

void UFortCheatManager::SetHealthPercent(float Percent)
{
}

void UFortCheatManager::SetHideEnemyIndicators(const bool bEnabled)
{
}

void UFortCheatManager::SetHideNonEnemyIndicators(const bool bEnabled)
{
}

void UFortCheatManager::SetHideSpatialCustomizationIcons(bool bShouldHide)
{
}

void UFortCheatManager::SetHideSpatialCustomizationText(bool bShouldHide)
{
}

void UFortCheatManager::SetImprovedDBNO(bool bEnable)
{
}

void UFortCheatManager::SetInfiniteAmmo(bool bInValue)
{
}

void UFortCheatManager::SetInfiniteConsumables(bool bInValue)
{
}

void UFortCheatManager::SetInputPresetName(const FString& PresetName)
{
}

void UFortCheatManager::SetInteractExtent(float Extent)
{
}

void UFortCheatManager::SetInteractionDistances(float InteractionDistance, float InteractionHighlightDistance)
{
}

void UFortCheatManager::SetJumpStaminaCost(FName ModeName)
{
}

void UFortCheatManager::SetLFG(bool bLFG)
{
}

void UFortCheatManager::SetLocalPlayerReady(bool bReady)
{
}

void UFortCheatManager::SetMaxClouds(int32 MaxClouds)
{
}

void UFortCheatManager::SetMinigameClassSlot(int32 ClassSlotIndex)
{
}

void UFortCheatManager::SetNavIndestructibility(bool bMakeIndestructible)
{
}

void UFortCheatManager::SetPartyLocation(EFortPartyMemberLocation NewLocation)
{
}

void UFortCheatManager::SetPersistenceSharedProject(const FString& ProjectId)
{
}

void UFortCheatManager::SetReplaySpotLightAngles(float InnerAngle, float OuterAngle)
{
}

void UFortCheatManager::SetReplaySpotLightColor(int32 R, int32 G, int32 B)
{
}

void UFortCheatManager::SetReplaySpotLightIntensity(float Intensity)
{
}

void UFortCheatManager::SetReplaySpotLightRadius(float Radius)
{
}

void UFortCheatManager::SetReplaySpotLightTemperature(float Temp)
{
}

void UFortCheatManager::SetReplStat(EFortReplicatedStat::Type Stat, int32 Amount)
{
}

void UFortCheatManager::SetRespawnTimerOverride(float TimeUntilRespawn)
{
}

void UFortCheatManager::SetRiftCosmeticState(ERiftCosmeticState NewValue)
{
}

void UFortCheatManager::SetScriptedPawnLocation(float X, float Y, float Z)
{
}

void UFortCheatManager::SetScriptedPawnRotation(float Yaw)
{
}

void UFortCheatManager::SetScriptedPawnTargeting(bool bIsTargeting)
{
}

void UFortCheatManager::SetScriptedPawnVariantChannel(const FString& ChannelTag, const FString& ActiveTag)
{
}

void UFortCheatManager::SetShieldPercent(float Percent)
{
}

void UFortCheatManager::SetSignalInStormPercent(float Percent)
{
}

void UFortCheatManager::SetTeam(int32 TeamIndex)
{
}

void UFortCheatManager::SetTeamOnScriptedPawn(int32 NewTeamIndex)
{
}

void UFortCheatManager::SetTimeOfDay(const FString& NewTimeOfDay)
{
}

void UFortCheatManager::SetTimeOfDayAbsoluteSpeed(float NewTimeOfDaySpeed)
{
}

void UFortCheatManager::SetTimeOfDayInHours(float TimeOfDayInHours)
{
}

void UFortCheatManager::SetTimeOfDaySpeed(float NewTimeOfDaySpeedFactor)
{
}

void UFortCheatManager::SetUnlimitedHealth(bool bInValue)
{
}

void UFortCheatManager::SetVehicleConfigVariable(const FString& VehicleName, const FString& ConfigName, float ConfigValue)
{
}

void UFortCheatManager::SetVehicleFuel(float FuelAmount)
{
}

void UFortCheatManager::SetVehicleTricksEnabled(const bool bNewValue)
{
}

void UFortCheatManager::SetViewportResolution(int32 resx, int32 resy)
{
}

void UFortCheatManager::SetWallTimer(float Seconds)
{
}

void UFortCheatManager::SetWeaponModToCurrentWeaponAtSlot(const FString& WeaponModName, int32 Index)
{
}

void UFortCheatManager::SetWorldDaysElapsed(float days)
{
}

bool UFortCheatManager::ShouldUseNewHeroLoadoutUI(const APlayerController* PC)
{
	return false;
}

void UFortCheatManager::ShowActiveGameplayModifiers()
{
}

void UFortCheatManager::ShowAllMinimapIcons()
{
}

void UFortCheatManager::ShowEventsDebugInfo(bool bShowDebugInfo)
{
}

void UFortCheatManager::ShowFakeError(const FString& DisplayString, const FString& ErrorCode)
{
}

void UFortCheatManager::ShowGameplayCaptureUI()
{
}

void UFortCheatManager::ShowHighlightSummary()
{
}

void UFortCheatManager::ShowHUDElement(FGameplayTag HUDElementTag)
{
}

void UFortCheatManager::ShowLootPlacement(const FGameplayTag& InTag)
{
}

void UFortCheatManager::SimulateAuthTickenExpiration()
{
}

void UFortCheatManager::SimulateLoot(const FName TierGroup, int32 LootTier, int32 LootLevel)
{
}

void UFortCheatManager::SimulateLootDrops()
{
}

void UFortCheatManager::SpawnAIFromSpawnerData(const FString& AISpawnerDataName)
{
}

void UFortCheatManager::SpawnAIFromSpawnerDataAtLocation(const FString& AISpawnerDataName, const float X, const float Y, const float Z, const float Pitch, const float Yaw, const float Roll)
{
}

void UFortCheatManager::SpawnAIFromSpawnerDataInFormation(const FString& AISpawnerDataName, int32 RowWidth, int32 ColumnDepth, float Spacing)
{
}

void UFortCheatManager::SpawnAIGroup(const FString& SpawnGroupName)
{
}

void UFortCheatManager::SpawnAIGroupFromExternalSpawner(const FString& SpawnGroupName)
{
}

void UFortCheatManager::SpawnAIGroupWithUpgrade(const FString& SpawnGroupName, const FString& UpgradeName)
{
}

void UFortCheatManager::SpawnAndDriveVehicle(const FString& VehicleName, int32 ForcedMaterialVariantIndex)
{
}

void UFortCheatManager::SpawnAthenaSupplyDrop(const FString& SupplyDropInfoName, const bool bShouldCenterGroundCheckAtFoundLocation, const float Radius)
{
}

void UFortCheatManager::SpawnBot(const FString& BotArchetype)
{
}

void UFortCheatManager::SpawnContainer(const FString& ContainerClassName)
{
}

AFortPlayerPawn* UFortCheatManager::SpawnEnemyPlayer(float MaxHealth, float MaxShield, int32 TeamIndex)
{
	return nullptr;
}

void UFortCheatManager::SpawnFoodFightObjective()
{
}

AFortPlayerPawn* UFortCheatManager::SpawnFriendlyPlayer(float MaxHealth, float MaxShield)
{
	return nullptr;
}

void UFortCheatManager::SpawnGroupOfScriptedPawnOnGrid(int32 Rows, int32 Columns, float RowPadding, float ColumnPadding, const FString& ProfileName, const float X, const float Y, const float Z, const float Pitch, const float Yaw, const float Roll)
{
}

AFortPawn* UFortCheatManager::SpawnPawn(const FString& PawnType)
{
	return nullptr;
}

void UFortCheatManager::SpawnPhysicsProp(const FString& PropName, int32 Count, bool bSpawnAwake, bool bCanBeDamaged, bool bRotate90Degrees)
{
}

void UFortCheatManager::SpawnPhysicsPropOverhead(const FString& PropName, int32 Count, bool bSpawnAwake, bool bCanBeDamaged, bool bRotate90Degrees, float OverheadSpawnHeightOffset, float SpawnMassOverride)
{
}

void UFortCheatManager::SpawnPhysicsPropScaled(const FString& PropName, float ScaleX, float ScaleY, float ScaleZ, bool bSpawnAwake, bool bCanBeDamaged, bool bRotate90Degrees)
{
}

AFortPickup* UFortCheatManager::SpawnPickup(const FString& ItemName, int32 NumItems, float SpawnDistance, float SpawnRotation)
{
	return nullptr;
}

void UFortCheatManager::SpawnReplaySpotLight()
{
}

void UFortCheatManager::SpawnReplaySpotLightEx(float X, float Y, float Z, float Yaw, float Pitch, int32 R, int32 G, int32 B, float InnerAngle, float OuterAngle, float Intensity, float Radius, float Temp)
{
}

AFortPlayerPawn* UFortCheatManager::SpawnScriptedPawn(const FString& ProfileName)
{
	return nullptr;
}

AFortPlayerPawn* UFortCheatManager::SpawnScriptedPawnAtLocation(const FString& ProfileName, const float X, const float Y, const float Z, const float Pitch, const float Yaw, const float Roll)
{
	return nullptr;
}

void UFortCheatManager::SpawnScriptedPawnsInFormation(const FString& ProfileName, int32 RowWidth, int32 ColumnDepth, float Spacing, float Health, float Shields)
{
}

AFortPlayerPawn* UFortCheatManager::SpawnSimplePawn()
{
	return nullptr;
}

void UFortCheatManager::SpawnTrackedPawnAtLocation(const FString& TrackedPawnName, bool bFriendly, const float X, const float Y, const float Z, const float Pitch, const float Yaw, const float Roll, const float Health, const float Shield)
{
}

void UFortCheatManager::SpawnTrackedPickupAtLocation(const FString& TrackedActorName, const FString& TrackedActorClass, int32 Quantity, const float X, const float Y, const float Z, const float Pitch, const float Yaw, const float Roll)
{
}

void UFortCheatManager::SpawnTrackedVehicleAtLocation(const FString& TrackedActorName, const FString& TrackedActorClass, bool bEnterVehicle, const float X, const float Y, const float Z, const float Pitch, const float Yaw, const float Roll)
{
}

AActor* UFortCheatManager::SpawnVehicle(const FString& VehicleName, int32 ForcedMaterialVariantIndex, float GroundHeightOffset)
{
	return nullptr;
}

void UFortCheatManager::SpawnWeaponWithModSets(const FString& WeaponName)
{
}

void UFortCheatManager::SpendBars(int32 Amount)
{
}

void UFortCheatManager::StartFillFloorMovement()
{
}

void UFortCheatManager::StartGameplayDebugger(const FString ForceClientTrigger)
{
}

void UFortCheatManager::StartLavaMovement()
{
}

void UFortCheatManager::StartLiveStreamingWindow(float Seconds)
{
}

void UFortCheatManager::StartMinigame()
{
}

void UFortCheatManager::StartWeatherEvent(int32 WeatherEventIndex, float Duration)
{
	APlayerController* PlayerController = GetOuterAPlayerController();
	if (PlayerController->GetNetMode() != NM_Client)
	{
		if (GetWorld())
		{
			TScriptInterface<IFortTimeOfDayManagerInterface> TimeOfDayManager = UFortKismetLibrary::GetContextualTimeOfDayManager(this);
			if (TimeOfDayManager)
			{
				if (UFortTimeOfDayWeatherComponent* WeatherComponent = TimeOfDayManager->GetWeatherComponent())
				{
					WeatherComponent->ForceStartWeatherEvent(WeatherEventIndex, Duration);
				}
			}
		}
	}
	else
	{
		CastChecked<AFortPlayerController>(PlayerController)->ServerCheat(FString::Printf(TEXT("StartWeatherEvent %d %f"), WeatherEventIndex, Duration));
	}
}

void UFortCheatManager::Stats_ClearCohortLeaderboardCache()
{
}

void UFortCheatManager::Stats_ClearGlobalLeaderboardCache()
{
}

void UFortCheatManager::Stats_ClearPlayerStatsCache()
{
}

void UFortCheatManager::StopDummyDebugEncounter()
{
}

void UFortCheatManager::StopHighlights()
{
}

void UFortCheatManager::SummonLoadIfNeeded(const FString& ClassName, float ZOffset, float YRotation)
{
}

void UFortCheatManager::SwitchTeam()
{
}

void UFortCheatManager::TakeGameplayAutomationScreenshot(const FString& ScreenshotName, const FString& MapName, const float& MaxGlobalError, const float& MaxLocalError)
{
}

void UFortCheatManager::TakeoverAIPawn()
{
}

void UFortCheatManager::TakeoverScriptedPawn()
{
}

void UFortCheatManager::TeleportAllPlayerControlledCharactersToSelf()
{
}

void UFortCheatManager::TeleportToActor(const FString& ClassOrInstanceName)
{
}

void UFortCheatManager::TeleportToLocation(float X, float Y, float Z)
{
}

void UFortCheatManager::TeleportToMapMarker()
{
}

void UFortCheatManager::TeleportToMapMarkerAir()
{
}

void UFortCheatManager::TeleportToMapMarkerGround()
{
}

void UFortCheatManager::TeleportToMe()
{
}

void UFortCheatManager::TeleportToSafeZone()
{
}

void UFortCheatManager::TeleportToSafeZoneNext()
{
}

void UFortCheatManager::TestAllDevPartyMembers()
{
}

void UFortCheatManager::TestCalendarEvents(const FString& EventsString)
{
}

void UFortCheatManager::TestCancelLobby()
{
}

void UFortCheatManager::TestChangePartyPrivacy(bool bPrivate, bool bLeaderFriendsOnly, bool bLeaderInvitesOnly)
{
}

void UFortCheatManager::TestChangePartySize(int32 NewSize)
{
}

void UFortCheatManager::TestCheckFavorite()
{
}

void UFortCheatManager::TestDisconnect()
{
}

void UFortCheatManager::TestEncryptAPI(const FString& InUserId, const FString& InSessionId)
{
}

void UFortCheatManager::TestFindTeleport(float X, float Y, float Z)
{
}

void UFortCheatManager::TestJoin()
{
}

void UFortCheatManager::TestLeaveGame()
{
}

void UFortCheatManager::TestPartyMember(const FString& ContextName, const FString& OptionalFriend)
{
}

void UFortCheatManager::TestPartyMemberRange(int32 StartIndex, int32 EndIndex)
{
}

void UFortCheatManager::TestRegenId()
{
}

void UFortCheatManager::TestSafeZoneLocations(int32 NumPasses, int32 PhaseToDraw)
{
}

void UFortCheatManager::TestSuddenPortChange(uint32 NumConnections)
{
}

void UFortCheatManager::TestTournamentOver()
{
}

void UFortCheatManager::ToggleAIAnim()
{
}

void UFortCheatManager::ToggleAIDespawning()
{
}

void UFortCheatManager::ToggleAIDirectorLogging()
{
}

void UFortCheatManager::ToggleAISpawnCap()
{
}

void UFortCheatManager::ToggleAISpawning()
{
}

void UFortCheatManager::ToggleAutoRestartMinigame()
{
}

void UFortCheatManager::ToggleBuildingActorsTransparency()
{
}

void UFortCheatManager::ToggleBuildingHighlights()
{
}

void UFortCheatManager::ToggleContextMenus()
{
}

void UFortCheatManager::ToggleDebugHUDObjectiveHeight()
{
}

void UFortCheatManager::ToggleDrawRunVariationDebug()
{
}

void UFortCheatManager::ToggleDrawTargetSelectionDebug()
{
}

void UFortCheatManager::ToggleDrawTargetSelectionDebugByClass(TSubclassOf<AActor> TargetSelectionDebugSourceClass)
{
}

void UFortCheatManager::ToggleDrawTurnTransitionDebug()
{
}

void UFortCheatManager::ToggleEncounterEQSDebug()
{
}

void UFortCheatManager::ToggleEncounterModifierTags()
{
}

void UFortCheatManager::ToggleExplorationBadgeView()
{
}

void UFortCheatManager::ToggleExplorationLogging()
{
}

void UFortCheatManager::ToggleFreezeAILOD()
{
}

void UFortCheatManager::ToggleGameDifficultyHUD()
{
}

void UFortCheatManager::ToggleGamepadPlaytest() const
{
}

void UFortCheatManager::ToggleHeroVisibility()
{
}

void UFortCheatManager::ToggleIgnoreAll()
{
}

void UFortCheatManager::ToggleImprovedDBNO()
{
}

void UFortCheatManager::ToggleInfiniteAmmo()
{
}

void UFortCheatManager::ToggleInfiniteConsumables()
{
}

void UFortCheatManager::ToggleInfiniteDurability()
{
}

void UFortCheatManager::ToggleInfiniteStamina()
{
}

void UFortCheatManager::ToggleIntensityGraph()
{
}

void UFortCheatManager::ToggleIntensityHUD()
{
}

void UFortCheatManager::ToggleInteractTrace()
{
}

void UFortCheatManager::ToggleInWorldScoreNumbers()
{
}

void UFortCheatManager::ToggleIsLobbyTimerPaused()
{
}

void UFortCheatManager::ToggleItemIdsOnCards()
{
}

void UFortCheatManager::ToggleLogCharacterCustomization()
{
}

void UFortCheatManager::ToggleMaxAIHUD()
{
}

void UFortCheatManager::ToggleMustUseJetpackToggle()
{
}

void UFortCheatManager::ToggleNoCoolDown()
{
}

void UFortCheatManager::TogglePhoebeIgnorePlayers()
{
}

void UFortCheatManager::TogglePickupSpline()
{
}

void UFortCheatManager::TogglePIDContributionsGraph()
{
}

void UFortCheatManager::TogglePIDValuesGraph()
{
}

void UFortCheatManager::TogglePlayerNames()
{
}

void UFortCheatManager::ToggleQuickEdit()
{
}

void UFortCheatManager::ToggleRBAN()
{
}

void UFortCheatManager::ToggleShotLogging()
{
}

void UFortCheatManager::ToggleSimulatedSquadSpeaking()
{
}

void UFortCheatManager::ToggleSkipNight()
{
}

void UFortCheatManager::ToggleSmartBuild()
{
}

void UFortCheatManager::ToggleSpawningEnabled()
{
}

void UFortCheatManager::ToggleSpawnPointsHUD()
{
}

void UFortCheatManager::ToggleTreeVisibility()
{
}

void UFortCheatManager::ToggleUnlimitedAIHealth()
{
}

void UFortCheatManager::ToggleUnlimitedHealth()
{
}

void UFortCheatManager::ToggleUseNewItemCards()
{
}

void UFortCheatManager::ToggleUtilitiesGraph()
{
}

void UFortCheatManager::ToggleVoiceDebug()
{
}

void UFortCheatManager::ToggleWalkOnWalls()
{
}

void UFortCheatManager::ToggleWindDebugDeltaBoundsDisplay()
{
}

void UFortCheatManager::ToggleWindDebugDisplay(float NewRefreshRate)
{
}

void UFortCheatManager::ToggleWindDebugVolumeDisplay()
{
}

void UFortCheatManager::ToggleWorldRendering(bool bIsWorldRendering)
{
}

void UFortCheatManager::TriggerDelayReturnToLobby(int32 MinTime, int32 MaxTime)
{
}

void UFortCheatManager::TriggerEndOfMatch()
{
}

void UFortCheatManager::TriggerOutOfStaminaFeedback()
{
}

void UFortCheatManager::TurnOffAllReplaySpotLightsDebugDraw()
{
}

void UFortCheatManager::TurnOnAllReplaySpotLightsDebugDraw()
{
}

void UFortCheatManager::TutorialAddHidden(FName Hidden)
{
}

void UFortCheatManager::TutorialAddHighlight(FName Highlight)
{
}

void UFortCheatManager::TutorialListAll()
{
}

void UFortCheatManager::TutorialListHidden()
{
}

void UFortCheatManager::TutorialListHighlights()
{
}

void UFortCheatManager::TutorialRemoveHidden(FName Hidden)
{
}

void UFortCheatManager::TutorialRemoveHighlight(FName Highlight)
{
}

void UFortCheatManager::UnforceAILODs()
{
}

void UFortCheatManager::UnloadGameFeaturePlugin(const FString& GameFeaturePluginURL)
{
}

void UFortCheatManager::UnloadGameFeaturePluginViaFeatureName(const FString& GameFeatureName)
{
}

void UFortCheatManager::UnlockDebugCamera()
{
}

void UFortCheatManager::UnlockPerk(int32 Count)
{
}

void UFortCheatManager::UploadLogs(const FString& LogPrefix, int32 TailSizeKb)
{
}

void UFortCheatManager::ViewStuck()
{
}

void UFortCheatManager::VkPalette_AddLinkCode(const FOnlineLinkId& LinkId)
{
}

void UFortCheatManager::VkPalette_Clear()
{
}

void UFortCheatManager::VkPalette_RemoveLinkCode(const FOnlineLinkId& LinkId)
{
}

void UFortCheatManager::WannaGun()
{
}

void UFortCheatManager::WargameDebug(bool Value)
{
}

void UFortCheatManager::WriteLevelSaveComponentsToDisk()
{
}

void UFortCheatManager::WriteLootReport()
{
}

void UFortCheatManager::WriteSharedPersistenceValue()
{
}
