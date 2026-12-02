// Copyright (c) 2026 Isrion Team. All Rights Reserved.

using UnrealBuildTool;

public class IsrionCloth : ModuleRules
{
	public IsrionCloth(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"InputCore",
				"GeometryCore",
				"GeometryFramework",
				"GeometryScriptingCore",
				"ClothingSystemRuntimeInterface",
				"ClothingSystemRuntimeCommon",
				"ChaosCloth"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore"
			}
		);
	}
}
