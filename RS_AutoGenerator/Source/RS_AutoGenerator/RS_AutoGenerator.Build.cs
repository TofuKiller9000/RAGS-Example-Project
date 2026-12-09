// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class RS_AutoGenerator : ModuleRules
{
	public RS_AutoGenerator(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;


        PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });

		PrivateDependencyModuleNames.AddRange(new string[] {  });

        PrivateDependencyModuleNames.AddRange(new string[]
            {
            "MediaAssets",
            "MetasoundFrontend",
            "MetasoundEngine",
            "Slate",
            "SlateCore",
            "AssetRegistry"});

        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new string[]
            {
              "MetasoundEditor",
              "Blutility",
              "UnrealEd",
              "EditorSubsystem",
              "AssetTools",
              "ContentBrowser",
              "UMGEditor",
              "EditorScriptingUtilities"
            }
            );
        }
    }
}
