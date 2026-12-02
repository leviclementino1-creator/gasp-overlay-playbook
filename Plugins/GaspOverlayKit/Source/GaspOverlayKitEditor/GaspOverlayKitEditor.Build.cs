using UnrealBuildTool;

public class GaspOverlayKitEditor : ModuleRules
{
	public GaspOverlayKitEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "GaspOverlayKit" });
		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",        // FKismetEditorUtilities, FBlueprintEditorUtils, exporters
			"BlueprintGraph",  // UK2Node_VariableGet
			"AnimGraph",       // the UAnimGraphNode_* editor nodes
			"AnimGraphRuntime",// the FAnimNode_* they wrap
			"AssetTools",      // creating assets with a factory
			"AssetRegistry",
			"Niagara"          // rapid iteration parameters
		});
	}
}
