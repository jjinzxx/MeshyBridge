using UnrealBuildTool;

public class MeshyBridge : ModuleRules
{
	public MeshyBridge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"HTTP",
			"Json",
			"JsonUtilities",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"Slate",
			"SlateCore",
			"EditorStyle",
			"AssetTools",
			"GLTFExporter",   // GLB/GLTF import support
			"ContentBrowser",
			"DesktopPlatform",
			"ImageWrapper",
		});
	}
}
