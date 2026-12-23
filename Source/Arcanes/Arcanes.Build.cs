using UnrealBuildTool;

public class Arcanes : ModuleRules
{
	public Arcanes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule",
			"ApplicationCore", "Slate", "SlateCore" // couch coop : aiguillage des manettes
		});
	}
}
