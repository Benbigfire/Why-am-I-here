using UnrealBuildTool;

public class ArcanesEditorTarget : TargetRules
{
	public ArcanesEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Arcanes");
	}
}
