// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Extraccion : ModuleRules
{
	public Extraccion(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		PublicIncludePaths.AddRange(new string[] {
			"Extraccion",
			"Extraccion/Variant_Platforming",
			"Extraccion/Variant_Platforming/Animation",
			"Extraccion/Variant_Combat",
			"Extraccion/Variant_Combat/AI",
			"Extraccion/Variant_Combat/Animation",
			"Extraccion/Variant_Combat/Gameplay",
			"Extraccion/Variant_Combat/Interfaces",
			"Extraccion/Variant_Combat/UI",
			"Extraccion/Variant_SideScrolling",
			"Extraccion/Variant_SideScrolling/AI",
			"Extraccion/Variant_SideScrolling/Gameplay",
			"Extraccion/Variant_SideScrolling/Interfaces",
			"Extraccion/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
