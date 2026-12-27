using UnrealBuildTool;
public class OceanAdventureEditorTarget : TargetRules
{
    public OceanAdventureEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_6;
        ExtraModuleNames.AddRange(new[] { "OceanAdventure", "OceanAdventureEditor" });
    }
}
