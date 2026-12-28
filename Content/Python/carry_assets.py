"""Install the revised wire basket and first-person carry meshes."""
import unreal as u

u.OrionMode.import_orion()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level("/Game/Orion/Pasaz")
mesh = u.load_asset("/Game/Orion/Models/LowCart")
assert mesh
cart = next(a for a in actors.get_all_level_actors() if a.actor_has_tag("Cart"))
cart.static_mesh_component.set_static_mesh(mesh)
assert levels.save_current_level()
