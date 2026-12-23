using UnrealBuildTool;

public class Arcanes : ModuleRules
{
	public Arcanes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule", "Slate", "SlateCore",
			"ApplicationCore" // couch coop : état de branchement des manettes
		});
	}
}
