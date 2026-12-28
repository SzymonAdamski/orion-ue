"""Generate the three Stereo props with Blender and export to Orion's mesh importer."""
import bpy
import struct
from pathlib import Path

DEST = Path(__file__).parent

def case(name, center, size, color, radius=.6):
    bpy.ops.mesh.primitive_cube_add(size=1, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.scale = size
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bevel = obj.modifiers.new("Rounded edges", 'BEVEL')
    bevel.width = radius
    bevel.segments = 3
    obj.modifiers.new("Face normals", 'WEIGHTED_NORMAL')
    obj["rgb"] = color

def dial(name, center, diameter, depth, color):
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=diameter/2, depth=depth,
                                      location=center, rotation=(0, 1.57079633, 0))
    obj = bpy.context.object
    obj.name = name
    bevel = obj.modifiers.new("Rounded rim", 'BEVEL')
    bevel.width = .24
    bevel.segments = 3
    obj["rgb"] = color

def finish(name):
    graph = bpy.context.evaluated_depsgraph_get()
    vertices = []
    for obj in list(bpy.context.scene.objects):
        evaluated = obj.evaluated_get(graph)
        mesh = evaluated.to_mesh()
        mesh.calc_loop_triangles()
        for tri in mesh.loop_triangles:
            # Blender's right-handed coordinates become Unreal's left-handed coordinates.
            # Unreal's mesh description uses the opposite front-face winding.
            for loop in tri.loops:
                v = evaluated.matrix_world @ mesh.vertices[mesh.loops[loop].vertex_index].co
                n = evaluated.matrix_world.to_3x3() @ mesh.corner_normals[loop].vector
                vertices.append((v.x, -v.y, v.z, n.x, -n.y, n.z, *obj["rgb"]))
        evaluated.to_mesh_clear()
    with (DEST / (name + ".meshbin")).open("wb") as stream:
        stream.write(struct.pack("<ii", len(vertices), len(vertices)))
        for v in vertices:
            stream.write(struct.pack("<9f", *v))
        stream.write(struct.pack("<%di" % len(vertices), *range(len(vertices))))
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
charcoal = (.073,.068,.052)
rubber = (.025,.027,.025)
metal = (.33,.29,.21)
oxide = (.165,.08,.04)
display = (.086,.15,.13)

case("CRT housing",(2,0,1),(46,57,47),charcoal,4)
case("Back of tube",(22,0,-1),(15,39,35),rubber,4)
case("Plastic bezel",(-21,0,2),(6,56,46),(.17,.135,.086),3)
case("Gasket",(-24,0,4),(1.4,49,35),rubber,3)
case("Curved glass",(-25,0,4),(3.8,46,32),display,1.8)
case("Reflection",(-26.6,-7,14),(.16,24,1.7),(.114,.177,.155),.08)
for side in [-1,1]:
    case("Foot",(1,side*19,-24),(30,5,4),rubber)
    for z in range(-10,14,3):
        case("Air vent",(7,side*28.5,z),(24,.32,1.2),rubber,.13)
for y in [-7,0,7,17]:
    dial("Front control",(-24,y,-16),2.1,1.35,metal)
finish("TubeTV")

case("Amp cover",(0,0,0),(39,47,16),charcoal,1.6)
case("Brushed aluminium face",(-20,0,0),(2.3,47,14.7),metal,.5)
case("Tuner glass",(-21.3,-4.8,3),(.55,29,5.2),rubber,.25)
case("Frequency needle",(-21.65,-9,3),(.12,.6,3),(.49,.135,.022),.05)
for y in range(-17,9,2):
    case("Dial tick",(-21.65,y,3.8),(.15,.26,1.5),(.48,.4,.24),.03)
for i,y in enumerate([-16,-10,-4,2,15]):
    dial("Knob",(-22.34,y,-3),6.8 if i==4 else 3.2,2.4,charcoal)
for y in range(-16,17,3):
    case("Cooling slot",(5,y,8),(19,1.1,.22),rubber,.08)
finish("Receiver")

case("Radio case",(0,0,0),(28,57,26),(.092,.13,.133),2.7)
case("Cassette housing",(-14,0,-3),(1.2,16,12),charcoal,1)
case("Cassette window",(-15,0,-2),(.85,11,5),display,.35)
case("Frequency band",(-14.65,0,7),(1,25,4),rubber,.35)
for y in [-19,19]:
    dial("Speaker surround",(-14.6,y,-1),17,2,metal)
    dial("Speaker cone",(-15.9,y,-1),14,1.35,rubber)
    dial("Dust cap",(-16.8,y,-1),5,1.1,charcoal)
case("Handle grip",(3,0,16),(3.8,28,2.6),rubber,1)
for y in [-13,13]:
    case("Handle mount",(3,y,14),(3.5,2.9,6.1),rubber)
for y in range(-9,10,3):
    case("Tape key",(-3,y,13.4),(4.1,2.1,1.7),oxide,.4)
finish("Boombox")
