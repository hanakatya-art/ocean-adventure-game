using UnrealBuildTool;

public class OceanAdventureEditor : ModuleRules
{
    public OceanAdventureEditor(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "AssetRegistry", "ImageWrapper"
        });
    }
}
