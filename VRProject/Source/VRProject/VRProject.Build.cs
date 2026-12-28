using UnrealBuildTool;

public class VRProject : ModuleRules
{
    public VRProject(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine" });
        PrivateDependencyModuleNames.AddRange(new[] {
            "ApplicationCore", "HeadMountedDisplay", "HTTP", "ImageCore", "InputCore",
            "Json", "Slate", "SlateCore", "UMG", "XRBase"
        });

        if (Target.Platform == UnrealTargetPlatform.Win64)
        {
            bEnableExceptions = true;
            PublicSystemLibraries.AddRange(new[] { "comdlg32.lib", "windowsapp.lib" });
        }
    }
}
