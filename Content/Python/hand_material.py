"""Set a matte fabric finish for the visible paws and jacket."""
import unreal as u
from import_art import mat

lib = u.MaterialEditingLibrary
prop = u.MaterialProperty
material = mat("M_PawCloth")
lib.delete_all_material_expressions(material)
color = lib.create_material_expression(material,u.MaterialExpressionVertexColor,-530,-100)
shade = lib.create_material_expression(material,u.MaterialExpressionMultiply,-290,-100)
shade.set_editor_property("const_b",.28)
lib.connect_material_expressions(color,"RGB",shade,"A")
lib.connect_material_property(shade,"",prop.MP_BASE_COLOR)
rough = lib.create_material_expression(material,u.MaterialExpressionConstant,-285,80)
rough.set_editor_property("r",.97)
lib.connect_material_property(rough,"",prop.MP_ROUGHNESS)
lib.recompile_material(material)
assert u.EditorAssetLibrary.save_loaded_asset(material)
for name in ["RightPaw","LeftPaw","CoatSleeve"]:
    mesh = u.load_asset("/Game/Orion/Models/" + name)
    mesh.set_material(0,material)
    assert u.EditorAssetLibrary.save_loaded_asset(mesh)
