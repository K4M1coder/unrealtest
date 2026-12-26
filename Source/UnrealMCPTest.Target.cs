using UnrealBuildTool;

public class UnrealMCPTestTarget : TargetRules
{
	public UnrealMCPTestTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("UnrealMCPTest");
	}
}
