from import_art import *
import os
for name in ['Tile','Plaster','Oak','Teal','Rust','Roof']:
    t=u.AssetImportTask()
    t.filename=os.path.abspath(os.path.join(u.Paths.project_dir(),'SourceArt',name+'.png'))
    t.destination_path='/Game/Orion/Surfaces'
    t.automated=True
    t.save=True
    t.replace_existing=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    m=u.AssetToolsHelpers.get_asset_tools().create_asset('M_'+name,'/Game/Orion',u.Material,u.MaterialFactoryNew())
    n=L.create_material_expression(m,u.MaterialExpressionTextureSample,-340,0)
    n.set_editor_property('texture',u.load_asset(t.destination_path+'/'+name))
    L.connect_material_property(n,'RGB',P.MP_BASE_COLOR)
    L.recompile_material(m)
    E.save_loaded_asset(m)
for name,col in {'Black':(.014,.017,.016),'Gold':(.33,.17,.047),'Red':(.28,.023,.012),'Paper':(.61,.48,.29),'Steel':(.115,.135,.133),'Lamp':(6,2.4,.75),'Neon':(1.3,4,3.8),'Amber':(3,.23,.043)}.items():
    mat('M_'+name,col,name in ('Lamp','Neon','Amber'))
