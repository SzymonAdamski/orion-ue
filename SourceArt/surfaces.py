from PIL import Image,ImageDraw,ImageChops,ImageEnhance
import random as r
from pathlib import Path
r.seed(45)
def noise(n,m):
 return Image.frombytes('L',(n,m),r.randbytes(n*m)).resize((768,768),Image.Resampling.BICUBIC)
for name,col in [('Plaster',(164,156,132)),('Tile',(150,146,126)),('Oak',(117,68,39)),('Teal',(41,87,83)),('Rust',(100,54,39)),('Roof',(88,91,84))]:
 a=Image.new('RGB',(768,768),col)
 d=ImageDraw.Draw(a)
 if name in ('Tile','Roof'):
  for y in range(0,768,128):
   for x in range(0,768,128):
    c=r.choice([.95,1,1.05,.82,1,.97,.92])
    d.rectangle((x,y,x+127,y+127),tuple(int(k*c) for k in col),outline=(46,43,35),width=2)
    if r.random()<.14:
     px=x+r.randrange(128)
     d.line([(px+r.randrange(-9,9),y+j) for j in range(0,129,8)],(42,40,36),2)
 if name=='Oak':
  for i in range(900):
   x=r.randrange(768);y=r.randrange(768)
   d.line((x,y,x+r.randint(-2,2),y+r.randint(5,200)),r.choice([(82,51,30),(137,85,51)]))
 dirt=Image.blend(noise(6,7),noise(31,35),.39)
 dirt=Image.blend(dirt,noise(300,300),.25)
 if name!='Tile':dirt=Image.blend(dirt,noise(140,5),.26)
 stain=dirt.point(lambda k:max(0,min(255,(k-144)*7)))
 a=Image.composite(Image.new('RGB',a.size,(35,28,21)),a,stain)
 a=ImageChops.multiply(a,Image.blend(noise(768,768),noise(18,19),.5).point(lambda k:150+k*.46).convert('RGB'))
 a.save(Path(__file__).parent/(name+'.png'))
