using UnrealBuildTool;
public class OrionTarget : TargetRules {
 public OrionTarget(TargetInfo Target):base(Target) {
  Type=TargetType.Game;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("Orion");
 }
}
