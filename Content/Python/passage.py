"""Generate the first playable map. Each prop stays editable in the level."""
import unreal as u, random as r
r.seed(97)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
spawn=actors.spawn_actor_from_class
path='/Game/Orion/Pasaz'
if u.EditorAssetLibrary.does_asset_exist(path):raise RuntimeError('Existing map protected')
assert levels.new_level(path)
V=u.Vector
R=u.Rotator
cube=u.load_asset('/Engine/BasicShapes/Cube')
cylinder=u.load_asset('/Engine/BasicShapes/Cylinder')
mats={}
def part(name,p,d,m,rot=(0,0,0),solid=True,asset=None):
    a=spawn(u.StaticMeshActor,V(*p),R(*rot))
    a.set_actor_label(name)
    c=a.static_mesh_component
    c.set_static_mesh(asset or cube)
    if m:
        if m not in mats:mats[m]=u.load_asset('/Game/Orion/M_'+m)
        c.set_material(0,mats[m])
    a.set_actor_scale3d(V(*(k/100 for k in d)))
    if not solid:c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return a
def trim(p,d,m,rot=(0,0,0)):
    return part('Detail',p,d,m,rot,False)
def disc(p,d,m,rot=(0,0,0)):
    return part('Round',p,d,m,rot,False,cylinder)
def text(p,s,size,yaw=180):
    a=spawn(u.TextRenderActor,V(*p),R(0,0,yaw))
    c=a.get_component_by_class(u.TextRenderComponent)
    c.set_text(s)
    c.set_world_size(size)
    c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    c.set_text_render_color(u.Color(255,195,120,255))
def point(p,color,power,radius):
    a=spawn(u.PointLight,V(*p))
    c=a.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property('intensity_units',u.LightUnits.UNITLESS)
    c.set_intensity(power)
    c.set_attenuation_radius(radius)
    c.set_light_color(u.LinearColor(*color,1))
    c.set_editor_property('source_radius',13)
def goods(i,x,y,h,yaw=0):
    n='Cart' if i==-1 else 'Loot'+str(i)
    mesh=u.load_asset('/Game/Orion/Models/'+n)
    z=h+2-mesh.get_bounding_box().min.z
    a=part(n,(x,y,z),(100,100,100),None,(0,0,yaw),True,mesh)
    a.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
    a.set_editor_property('tags',['Cart' if i==-1 else 'Item'])
# concourse and recessed showroom
for x in [-540,-180,180,540]:
    for y in [-540,-180,180,540]:
        part('Stone',(x,y,-10),(360,360,20),'Tile')
        trim((x,y,398),(360,360,16),'Roof')
for a in [-1,1]:
    part('Wall',(a*730,0,195),(20,1440,390),'Plaster')
    part('End',(0,730*a,195),(1440,20,390),'Plaster')
    part('Side wall',(385,a*393,195),(670,20,390),'Plaster')
    part('Display',(64,a*265,195),(28,260,390),'Teal')
    part('Closed',(64,a*558,195),(28,324,390),'Rust')
    for j in range(24):trim((47,a*556,6+j*12),(9,286,10),'Steel')
    for y in (134,392,703):
        part('Column',(43,a*y,195),(47,47,390),'Teal')
        for z in [12,104,311,363]:trim((43,a*y,z),(51,51,7),'Gold')
    for z in (4,115,353):
        trim((394,a*380,z),(632,7,8),'Oak')
    trim((45,a*265,180),(10,183,176),'Black')
    for j in range(3):
        trim((37,a*265,135+43*j),(7,210,12),'Oak',(a*(-12,10,5)[j],0,0))
    trim((-360,696*a,183),(704,34,350),'Teal')
    for j in range(6):
        part('Seat',(-637,j*104*a,51),(72,96,102),'Oak')
    trim((-323,a*420,3),(788,8,2),'Gold')
part('Lintel',(58,0,346),(40,270,88),'Oak')
trim((24,0,343),(18,565,81),'Black')
for z in [306,380]:trim((13,0,z),(6,570,3),'Gold')
text((10,0,319),'S T E R E O',63)
text((10,-221,333),'H I - F I',20)
text((10,221,333),'1 9 8 7',20)
for a in (-1,1):
    for j in range(5):trim((8,a*(164+j*6),345),(4,3,14+j*6),'Amber')
    trim((-310,a*401,370),(136,26,10),'Black')
    trim((-310,a*401,364),(126,10,3),'Neon')
for j in range(5):trim((63,0,297-8*j),(12,224,7),'Steel')
# Rear listening wall and record bins
part('Back',(703,0,180),(26,760,354),'Oak')
for j in range(-15,16):trim((684,j*24,190),(9,4,308),'Black')
for j in [-2,-1,1,2]:
    disc((670,j*70,215),(58,58,4),'Black',(0,90,0))
    disc((666,j*70,215),(20,20,4),'Amber' if j==1 else 'Gold',(0,90,0))
for a in (-1,1):
    y=a*247
    part('Speaker',(636,y,92),(76,78,184),'Oak')
    trim((596,y,92),(5,73,178),'Black')
    for z,sz in [(40,55),(107,54),(160,23)]:
        for i,m in enumerate(['Gold','Steel','Black']):disc((591-3*i,y,z),(sz*(1-i*.25),sz*(1-i*.25),4),m,(0,90,0))
    part('Bins',(355,a*339,43),(318,75,86),'Oak')
    for x in [220,480]:
        for j in range(10):
            if r.random()<.24:continue
            trim((x+j*3,a*339,102),(2,49,39),r.choice(['Black','Teal','Paper','Rust']),(0,r.uniform(-17,15),0))
part('Counter',(608,0,49),(84,322,98),'Teal')
part('Top',(608,0,101),(96,329,6),'Oak')
for z in (11,89):trim((564,0,z),(4,321,4),'Gold')
text((558,0,37),'A U D I O   /   V I D E O',27)
part('Listening station',(315,-179,40),(105,117,80),'Oak')
trim((315,-179,82),(110,121,4),'Black')
for j in range(4):trim((258,-179,18+j*16),(7,102,3),'Gold')
# Water damage, sagging ceiling, broken fittings
for j in range(12):
    trim((-685+j*122,0,388),(4,1439,7),'Steel')
for x,y,angle in [(-225,-247,29),(228,167,-25),(472,-180,17)]:
    trim((x,y,386),(115,113,6),'Black')
    trim((x,y,352),(104,104,6),'Roof',(angle,14,0))
    for k in range(3):disc((x-48,y+k*8,337),(1.6,1.6,83+k*14),'Black',(k*5,6,0))
for j in range(105):
    x,y=r.choice([(-92,-230),(432,267),(-510,124),(140,-201),(519,-178)])
    trim((x+r.uniform(-103,103),y+r.uniform(-74,74),1+j*.018),(r.uniform(5,28),r.uniform(6,23),1.2),r.choice(['Paper','Plaster','Steel','Roof']),(3,2,r.randrange(180)))
for j in range(6):
    trim((-118+j*12,290,5+j*3),(17,171,5),'Oak',(3,5,r.randint(-32,32)))
for x,y in [(442,-150),(440,147),(-430,0)]:
    trim((x,y,362),(118,26,9),'Black')
    trim((x,y,356),(113,16,3),'Lamp')
point((-405,38,280),(.62,.85,1),3100,660)
point((-115,-143,300),(1,.49,.21),3400,584)
point((299,90,270),(.39,.75,.83),2400,524)
point((481,-55,253),(1,.53,.21),4000,555)
for a in [-1,1]:point((-265,a*476,272),(.24,.62,.75),2200,465)
point((-185,219,218),(.34,.72,.91),1900,465)
point((360,-125,184),(1,.68,.39),1250,379)
for sign in [-1,1]:
    for j in range(3):
        x=206+143*j
        trim((x,sign*375,211),(108,5,148),'Black',(0,0,0))
        trim((x,sign*371,211),(100,4,139),'Paper')
        trim((x,sign*366,218),(86,4,112),['Rust','Teal','Black'][j])
        disc((x,sign*361,238),(65,65,4),'Steel',(90,0,0))
        disc((x,sign*357,238),(24,24,4),'Gold',(90,0,0))
        for k in range(7):
            trim((x-30+10*k,sign*361,185),(7,4,r.randint(10,32)),'Black')
    for j in range(4):
        trim((-80+7*j,sign*295,34+j*9),(58,38,7),'Rust',(0,0,11*j))
for j in range(4):
    trim((40,sign*185+15*j,241),(2,2,91+j*11),'Black',(8,2,0))
goods(-1,-300,39,0,0)
for entry in [(13,596,-94,104),(14,594,-12,104),(16,595,88,104),(15,311,-159,84),(7,324,329,86,90),(36,371,-329,86,-90),(3,590,137,104),(10,397,324,86,90),(1,320,-212,84)]:
    goods(*entry)
spawn(u.PlayerStart,V(-480,0,94))
assert levels.save_current_level()
