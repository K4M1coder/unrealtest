using UnrealBuildTool;

public class CodexMCPTestEditorTarget : TargetRules
{
	public CodexMCPTestEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CodexMCPTest");
	}
}
