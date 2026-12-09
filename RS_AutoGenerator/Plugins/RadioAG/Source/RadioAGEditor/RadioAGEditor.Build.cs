// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class RadioAGEditor : ModuleRules
{
    public RadioAGEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
            {
                "Core", 
                "CoreUObject",
                "Engine",
                "RadioAG",
                "MetasoundEditor",
                "MetasoundFrontend"
            }
        );

        PrivateDependencyModuleNames.AddRange(
            new string[]
            {
                "UnrealEd",
                "Blutility",
                "UMG",
                "UMGEditor",
                "MetasoundEngine"
            }
        );
    }
}