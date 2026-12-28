"""Form a shorter, wider basket from the existing cart mesh and export paw meshes."""
import struct
from pathlib import Path
import bpy

dest = Path(__file__).parent

def reshape_cart():
    src = (dest / "Cart.meshbin").read_bytes()
    count, indices = struct.unpack_from("<ii", src)
    out = bytearray(struct.pack("<ii", count, indices))
    for x, y, z, nx, ny, nz, r, g, b in struct.iter_unpack("<9f", src[8:8+36*count]):
        # Preserve wheels, chassis and the rear push handle. Adjust the wire basket.
        if x > -54 and z >= 60:
            y *= 1.095
            z = 62 + (z-62)*.78
            ny /= 1.095
            nz /= .78
            norm = (nx*nx+ny*ny+nz*nz)**.5
            nx, ny, nz = nx/norm, ny/norm, nz/norm
        out.extend(struct.pack("<9f", x,y,z,nx,ny,nz,r,g,b))
    out.extend(src[8+36*count:])
    (dest / "LowCart.meshbin").write_bytes(out)

def oval(name, pos, size, color, angle=0):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=16, ring_count=10, location=pos)
    obj = bpy.context.object
    obj.name = name
    obj.scale = size
    obj.rotation_euler.y = angle
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    for polygon in obj.data.polygons:
        polygon.use_smooth = True
    obj["rgb"] = color

def export(name):
    graph = bpy.context.evaluated_depsgraph_get()
    vertices = []
    for obj in bpy.context.scene.objects:
        evaluated = obj.evaluated_get(graph)
        mesh = evaluated.to_mesh()
        mesh.calc_loop_triangles()
        for tri in mesh.loop_triangles:
            for loop in tri.loops:
                v = evaluated.matrix_world @ mesh.vertices[mesh.loops[loop].vertex_index].co
                n = evaluated.matrix_world.to_3x3() @ mesh.corner_normals[loop].vector
                vertices.append((v.x, -v.y, v.z, n.x, -n.y, n.z, *obj["rgb"]))
        evaluated.to_mesh_clear()
    with (dest / (name+".meshbin")).open("wb") as stream:
        stream.write(struct.pack("<ii",len(vertices),len(vertices)))
        for v in vertices:
            stream.write(struct.pack("<9f",*v))
        stream.write(struct.pack("<%di" % len(vertices), *range(len(vertices))))
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)

reshape_cart()
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)

for name, side in [("RightPaw", 1), ("LeftPaw", -1)]:
    gray = (.235,.194,.154)
    coal = (.051,.044,.038)
    oval("Palm", (3.3,0,-.8), (5.4,3.8,2.1), gray)
    for i, width in enumerate([1.13,1.08,1.01,.92]):
        y=(i-1.6)*1.78
        oval("Finger", (7,y,.4), (3.2,width,1), gray,.2)
        oval("Curled tip", (9.5,y,1.15), (1.45,width,.82), coal,-.8)
    oval("Thumb", (4.2,side*3.5,1.13), (2.55,1.18,1.22), gray,-.58)
    oval("Cuff", (-1.6,0,-.85), (3.2,3.45,2.12), (.13,.07,.042))
    export(name)
oval("Faded jacket sleeve", (15,0,0), (16,3.55,2.9), (.093,.052,.034))
oval("Cuff seam", (28.4,0,0), (1.85,3.25,2.53), (.19,.09,.049))
export("CoatSleeve")
