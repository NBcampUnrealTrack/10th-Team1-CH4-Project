// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class NinjaAcademy : ModuleRules
{
	public NinjaAcademy(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[] {
        // Unreal default
        "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "ApplicationCore",

        // UI
        "UMG", "Slate", "SlateCore",

        // Session
        "OnlineSubsystem", "OnlineSubsystemUtils", "NetCore",

        // 접속 URL 옵션(닉네임) 인코딩/디코딩용 FGenericPlatformHttp
        "HTTP",

        // AI
        "AIModule", "NavigationSystem", "GameplayTasks",
        
        // Niagara
        "Niagara",

		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
