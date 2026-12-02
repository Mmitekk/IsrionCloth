// Copyright (c) 2026 Isrion Team. All Rights Reserved.

using UnrealBuildTool;

public class IsrionClothEditor : ModuleRules
{
	public IsrionClothEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
		SetupModulePhysicsSupport(Target);

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"InputCore",
				"IsrionCloth",
				"GeometryCore",
				"GeometryFramework",
				"GeometryScriptingCore",
				"GeometryScriptingEditor",
				"MeshDescription",
				"SkeletalMeshDescription",
				"ClothingSystemRuntimeInterface",
				"ClothingSystemRuntimeCommon",
				"ClothingSystemEditorInterface",
				"ClothingSystemEditor",
				"ChaosCloth"
			}
		);

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"Slate",
				"SlateCore",
				"RenderCore",
				"UnrealEd",
				"EditorFramework",
				"LevelEditor",
				"InteractiveToolsFramework",
				"EditorInteractiveToolsFramework",
				"ToolWidgets",
				"PropertyEditor",
				"WorkspaceMenuStructure",
				"AssetTools",
				"AssetRegistry",
				"ContentBrowser",
				"EditorStyle",
				"Projects",
				"StaticMeshEditor",
				"ToolMenus",
				"Json",
				"JsonUtilities",
				"Chaos",
				"ChaosCore"
			}
		);
	}
}
