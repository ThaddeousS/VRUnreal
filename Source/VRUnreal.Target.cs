using UnrealBuildTool;

public class VRUnrealTarget : TargetRules
{
	public VRUnrealTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("VRUnreal");
	}
}
