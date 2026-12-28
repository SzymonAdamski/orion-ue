"""Install the three new props in Pasaz without replacing the level."""
import unreal as u

u.OrionMode.import_orion()
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level("/Game/Orion/Pasaz")
present = {actor.get_actor_label() for actor in actors.get_all_level_actors()}
for name, label, x, y, height, yaw in [
    ('TubeTV', 'Telewizor kineskopowy', 494, 234, 0, -12),
    ('Receiver', 'Amplituner', 608, 44, 104, 0),
    ('Boombox', 'Boombox', 197, 338, 86, 90)
]:
    if label in present:
        continue
    mesh = u.load_asset('/Game/Orion/Models/' + name)
    assert mesh, name
    z = height + 1 - mesh.get_bounding_box().min.z
    actor = actors.spawn_actor_from_class(u.StaticMeshActor, u.Vector(x, y, z), u.Rotator(0, 0, yaw))
    actor.set_actor_label(label)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
    actor.set_editor_property('tags', ['Item'])
assert levels.save_current_level()
