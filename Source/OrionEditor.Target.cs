using UnrealBuildTool;
public class OrionEditorTarget : TargetRules {
 public OrionEditorTarget(TargetInfo Target):base(Target) {
  Type=TargetType.Editor;
  DefaultBuildSettings=BuildSettingsVersion.Latest;
  ExtraModuleNames.Add("Orion");
 }
}
