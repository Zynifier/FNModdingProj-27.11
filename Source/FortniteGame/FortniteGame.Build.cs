// Copyright Epic Games, Inc. All Rights Reserved.

using System.IO;
using UnrealBuildTool;

public class FortniteGame : ModuleRules
{
	public FortniteGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		ShadowVariableWarningLevel = WarningLevel.Off;
		bUseUnity = true;

		PublicIncludePaths.AddRange(new string[]
		{
			ModuleDirectory,
			Path.Combine(ModuleDirectory, "Public"),
			Path.Combine(ModuleDirectory, "Private"),
		});

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"NetCore",
			"Slate",
			"SlateCore",
			"AIModule",
			"Account",
			"AmbientAudio",
			"AnimGraphRuntime",
			"AnimationBudgetAllocator",
			"AnimationCore",
			"AnimationLayeringRuntime",
			"AnimationSharing",
			"AssembledMeshSystem",
			"AssetRegistry",
			"AudioExtensions",
			"AudioGameplay",
			"AudioGameplayVolume",
			"AudioMixer",
			"AudioModulation",
			"AudioShapes",
			"AudioWorldization",
			"BlueprintContext",
			"Buoyancy",
			"ChaosSolverEngine",
			"CinematicCamera",
			"ClientPilot",
			"ClothingSystemRuntimeInterface",
			"CommonConversationRuntime",
			"CommonInput",
			"CommonUI",
			"CommonUILegacy",
			"ContextualAnimation",
			"CoreOnline",
			"CosmeticsEarlyQRP",
			"CosmeticsFrameworkEvents",
			"CosmeticsFrameworkItems",
			"CosmeticsFrameworkLoadouts",
			"CosmeticsFrameworkModifiers",
			"Curie",
			"DataAssetDirectory",
			"DataDrivenGameplayEventRouter",
			"DataRegistry",
			"DaySequence",
			"DeltaFileSystem",
			"DeveloperSettings",
			"EnhancedInput",
			"EpicGameplayStatsRuntime",
			"EpicMediaBasePlayer",
			"EpicMediaCDNHostnames",
			"EpicMediaMetadataResolver",
			"EpicMediaOptions",
			"EpicMediaUtilities",
			"EpicStreamMediaSource",
			"FNOnlineFramework",
			"FieldNotification",
			"Foliage",
			"FortniteAI",
			"FortniteGameFramework",
			"FortniteVersion",
			"GameFeatures",
			"GameFeaturesFortnite",
			"GameSubCatalog",
			"GameplayAbilities",
			"GameplayCameras",
			"GameplayEventRouter",
			"GameplayMessages",
			"GameplayTags",
			"GameplayTasks",
			"Gauntlet",
			"GeometryCollectionEngine",
			"HeadMountedDisplay",
			"Hotfix",
			"IKRig",
			"InputCore",
			"IrisCore",
			"ItemizationCoreRuntime",
			"JsonUtilities",
			"Landscape",
			"LevelSequence",
			"LinkEntry",
			"LinkId",
			"LiveLinkInterface",
			"Lobby",
			"LocalizableMessage",
			"McpProfileSys",
			"MediaAssets",
			"MediaUtils",
			"MeshNetwork",
			"MetasoundEngine",
			"ModularGameplay",
			"MotionWarping",
			"Mover",
			"MovieScene",
			"NaniteDisplacedMesh",
			"NavigationSystem",
			"Niagara",
			"NiagaraAnimNotifies",
			"NiagaraCore",
			"OnlineSubsystemMcp",
			"OnlineSubsystemUtils",
			"Overlay",
			"Paper2D",
			"Party",
			"PhaseCommits",
			"PhysicsCore",
			"PlayspaceSystem",
			"Projects",
			"ProxyTable",
			"Rejoin",
			"RenderCore",
			"ReplicationGraph",
			"SidecarSys",
			"SignificanceManager",
			"SmartObjectsModule",
			"SoundLibrary",
			"StructUtils",
			"SubtitlesWidgets",
			"Synthesis",
			"TargetingSystem",
			"UMG",
			"UnrealEngineExperimental",
			"VkEngineTypes",
			"VkPersistence",
			"Water",
			"WebBrowser",
			"WorldConditions",
		});

		CircularlyReferencedDependentModules.AddRange(new string[]
		{
			"FortniteAI",
		});

		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[]
			{
				"Blutility",
				"SourceControl",
				"UnrealEd",
			});
		}
	}
}
