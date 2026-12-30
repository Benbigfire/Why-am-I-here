using UnrealBuildTool;

public class Arcanes : ModuleRules
{
	public Arcanes(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule", "Slate", "SlateCore",
			"ProceduralMeshComponent", // le relief de la grande carte (ArcOuest)
			"DeveloperSettings", // les pages de réglages (ArcReglages)
			"MeshDescription", "StaticMeshDescription", "RenderCore", // les armes en pâte fabriquées par le joueur (ArcForge)
			"ApplicationCore" // couch coop : état de branchement des manettes
		});
	}
}
