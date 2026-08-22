// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class URAboros : ModuleRules
{
	public URAboros(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"HTTP",
			"Json",
			"JsonUtilities"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"URAboros",
			"URAboros/Variant_Platforming",
			"URAboros/Variant_Platforming/Animation",
			"URAboros/Variant_Combat",
			"URAboros/Variant_Combat/AI",
			"URAboros/Variant_Combat/Animation",
			"URAboros/Variant_Combat/Gameplay",
			"URAboros/Variant_Combat/Interfaces",
			"URAboros/Variant_Combat/UI",
			"URAboros/Variant_SideScrolling",
			"URAboros/Variant_SideScrolling/AI",
			"URAboros/Variant_SideScrolling/Gameplay",
			"URAboros/Variant_SideScrolling/Interfaces",
			"URAboros/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
