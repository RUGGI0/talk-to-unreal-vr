using UnrealBuildTool;

public class ManualPassthrough : ModuleRules
{
    public ManualPassthrough(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] {
            "AugmentedReality", "Core", "CoreUObject", "Engine", "OpenXR", "OpenXRHMD"
        });
    }
}
