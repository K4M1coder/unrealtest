using UnrealBuildTool;

public class UnrealMCPTestEditorTarget : TargetRules
{
	public UnrealMCPTestEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("UnrealMCPTest");
	}
}
