"""Flatten Godot GLB parts to centimetre mesh streams for OrionMode.import_orion."""
from pathlib import Path
import struct as s,json
def rotate(v,q):
 x,y,z,w=q
 a,b,c=v
 i,j,k=2*(y*c-z*b),2*(z*a-x*c),2*(x*b-y*a)
 return a+w*i+y*k-z*j,b+w*j+z*i-x*k,c+w*k+x*j-y*i
def convert(path):
 data=path.read_bytes()
 end=20+s.unpack_from('<I',data,12)[0]
 g=json.loads(data[20:end])
 def read(idx):
  a=g['accessors'][idx];view=g['bufferViews'][a['bufferView']]
  start=end+8+view.get('byteOffset',0)+a.get('byteOffset',0)
  fmt='<'+{5126:'fff',5123:'H',5125:'I',5121:'B'}[a['componentType']]
  return list(s.iter_unpack(fmt,data[start:start+a['count']*s.calcsize(fmt)]))
 verts=[];ids=[]
 for node in g['nodes']:
  if 'mesh' not in node:continue
  assert 'scale' not in node and 'matrix' not in node
  q=node.get('rotation',(0,0,0,1))
  t=node.get('translation',(0,0,0))
  for part in g['meshes'][node['mesh']]['primitives']:
   color=g['materials'][part['material']]['pbrMetallicRoughness'].get('baseColorFactor',[1]*4)
   base=len(verts)
   for pos,norm in zip(read(part['attributes']['POSITION']),read(part['attributes']['NORMAL'])):
    x,y,z=[a+b for a,b in zip(rotate(pos,q),t)]
    i,j,k=rotate(norm,q)
    verts.append((-100*z,100*x,100*y,-k,i,j,*color[:3]))
   ids.extend(base+i for (i,) in read(part['indices']))
 assert max(ids)<len(verts) and len(ids)%3==0
 with path.with_suffix('.meshbin').open('wb') as out:
  out.write(s.pack('<ii',len(verts),len(ids)))
  for v in verts:out.write(s.pack('<9f',*v))
  out.write(s.pack('<%di'%len(ids),*ids))
 print(path.stem,*(round(max(a)-min(a),1) for a in list(zip(*verts))[:3]))
for f in Path(__file__).parent.glob('*.glb'):convert(f)
