using UnrealBuildTool;

public class RPG : ModuleRules
{
    public RPG(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent"
        });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "UMG", "RenderCore", "RHI" });
    }
}
