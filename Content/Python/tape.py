"""Rebuild the camcorder material in Unreal Editor, before loading the level."""
import unreal as u
L=u.MaterialEditingLibrary
path='/Game/Orion/M_Hi8'
m=u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Hi8','/Game/Orion',u.Material,u.MaterialFactoryNew())
m.set_editor_property('material_domain',u.MaterialDomain.MD_POST_PROCESS)
m.set_editor_property('blendable_location',u.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
L.delete_all_material_expressions(m)
scene=L.create_material_expression(m,u.MaterialExpressionSceneTexture,-800,0)
scene.set_editor_property('scene_texture_id',u.SceneTextureId.PPI_POST_PROCESS_INPUT0)
fx=L.create_material_expression(m,u.MaterialExpressionCustom,-440,0)
pin=u.CustomInput()
pin.set_editor_property('input_name','SourceRGB')
fx.set_editor_property('inputs',[pin])
fx.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
fx.set_editor_property('description','Orion | Hi8 playback')
fx.set_editor_property('code',r"""
float2 uv=GetViewportUV(Parameters);
float2 q=uv*2.-1.;
float edge=dot(q,q);
float t=View.GameTime;
float frame=floor(t*25.);
float row=floor(uv.y*480.);
float jitter=frac(sin(dot(float2(row,frame),float2(12.32,34.41)))*4212.31)-.5;
float band=saturate(1.-abs(uv.y-frac(t*.098))*36.);
float2 p=.5+q*(.477+.021*edge);
p.y=lerp(p.y,(floor(p.y*480.)+.5)/480.,.48);
p.x+=jitter*(.00042+.0016*band)+sin(uv.y*35.+t*3.)*.00026;
float2 d=float2(.0013+edge*.001,0);
float3 mid=SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(p,14),14),14,true).rgb;
float3 a=SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(p-d,14),14),14,true).rgb;
float3 b=SceneTextureLookup(ClampSceneTextureUV(ViewportUVToSceneTextureUV(p+d,14),14),14,true).rgb;
float3 c=lerp(mid,(a+b)*.5,.32);
c.rb=lerp(c.rb,float2(a.r,b.b),.38);
float luma=dot(c,float3(.299,.587,.114));
c=lerp(c,luma.xxx,.18);
c=pow(max(c,0.),.91)*float3(.97,1.025,1.01)+float3(.021,.029,.033);
float grain=frac(52.982*frac(dot(floor(uv*float2(854.,480.))+frame*17.,float2(.06711056,.00583715))))-.5;
c*=1.-.145*edge-.026*cos(uv.y*480.*3.14159);
c+=grain*(.063+.035*band)+.009*jitter+.01*band;
return saturate(c);
""")
assert L.connect_material_expressions(scene,'Color',fx,'SourceRGB')
assert L.connect_material_property(fx,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
L.recompile_material(m)
u.EditorAssetLibrary.save_loaded_asset(m)
