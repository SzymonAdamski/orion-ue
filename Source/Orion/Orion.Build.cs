using UnrealBuildTool;
public class Orion : ModuleRules {
 public Orion(ReadOnlyTargetRules Target):base(Target){
 PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
 PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","PhysicsCore"});
 if(Target.bBuildEditor) PrivateDependencyModuleNames.AddRange(new[]{"UnrealEd","AssetRegistry","MeshDescription","StaticMeshDescription"});
 }
}
