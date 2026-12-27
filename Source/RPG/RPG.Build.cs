using UnrealBuildTool;

public class RPG : ModuleRules
{
    public RPG(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;
        // Match route tests and the native renderer at combat timing boundaries.
        FPSemantics = FPSemanticsMode.Precise;
        PublicDependencyModuleNames.AddRange(new[] {
            "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent"
        });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "UMG", "RenderCore", "RHI",
            "AudioMixer", "AudioMixerCore", "NonRealtimeAudioRenderer", "SignalProcessing" });
    }
}
