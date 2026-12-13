using UnrealBuildTool;

public class VRUnrealEditorTarget : TargetRules
{
	public VRUnrealEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("VRUnreal");
	}
}
