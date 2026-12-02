using UnrealBuildTool;

public class RacingSim : ModuleRules
{
	public RacingSim(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// each source file compiles on its own: several keep same-named helpers in anonymous
		// namespaces, which unity builds (files merged by whatever grouping UBT picks) collide on
		bUseUnity = false;
		// includes are written relative to the module folder ("Sim/...", "Track/...")
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core", "CoreUObject", "Engine", "InputCore",
			"PhysicsCore", "Chaos", "ProceduralMeshComponent", "Slate", "SlateCore", "RenderCore", "RHI", "AudioExtensions", "ImageWrapper", "ImageCore", "Sockets", "Networking", "Json"
		});

		// racing wheels and pedals: DirectInput, and XInput read directly (Unreal's gamepad input has a
		// 25% dead zone on the axis an Xbox-mode wheel steers with)
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PublicSystemLibraries.AddRange(new string[] { "dinput8.lib", "dxguid.lib", "xinput.lib" });
		}
	}
}
