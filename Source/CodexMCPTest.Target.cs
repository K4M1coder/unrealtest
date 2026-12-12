using UnrealBuildTool;

public class CodexMCPTestTarget : TargetRules
{
	public CodexMCPTestTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("CodexMCPTest");
	}
}
