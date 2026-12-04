using UnrealBuildTool;

public class KinnullGame : ModuleRules
{
    public KinnullGame(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "InputCore",
            "UMG", "Slate", "SlateCore"
        });
        PrivateDependencyModuleNames.AddRange(new string[] {
            "Json", "JsonUtilities"
        });
    }
}
