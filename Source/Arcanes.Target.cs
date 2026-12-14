using UnrealBuildTool;

public class ArcanesTarget : TargetRules
{
	public ArcanesTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Arcanes");
	}
}
