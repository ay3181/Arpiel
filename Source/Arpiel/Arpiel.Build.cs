// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Arpiel : ModuleRules
{
	public Arpiel(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"CoreOnline",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"MediaAssets",
			"Slate",
			"SlateCore",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"DeveloperSettings",
			"GeometryCollectionEngine",
			"NetCore",
			"NavigationSystem"
		});

		PrivateDependencyModuleNames.AddRange(new string[] {
			"AsyncLoadingScreen",
			"MoviePlayer",
			"RenderCore"
		});

		PublicIncludePaths.AddRange(new string[] {
			"Arpiel"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
