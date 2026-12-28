import unreal as u
E=u.EditorAssetLibrary
L=u.MaterialEditingLibrary
P=u.MaterialProperty
def mat(name,color=None,lit=False):
    path='/Game/Orion/'+name
    if E.does_asset_exist(path):return u.load_asset(path)
    m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Orion',u.Material,u.MaterialFactoryNew())
    n=L.create_material_expression(m,u.MaterialExpressionConstant3Vector if color else u.MaterialExpressionVertexColor,-360,0)
    if color:n.set_editor_property('constant',u.LinearColor(*color,1))
    L.connect_material_property(n,'',P.MP_EMISSIVE_COLOR if lit else P.MP_BASE_COLOR)
    L.recompile_material(m)
    E.save_loaded_asset(m)
    return m
def models():
    mat('M_Loot')
    u.OrionMode.import_orion()
if __name__=='__main__':models()
