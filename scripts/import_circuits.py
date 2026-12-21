"""Convert Tomislav Bacinger's f1-circuits.geojson to local metre coordinates.
Run python3 scripts/import_circuits.py path/to/f1-circuits.geojson path/to/route.json > src/Circuits.hpp
Attribution and terms in assets/CIRCUITS-LICENSE.txt.
"""
import json,math,sys
data={f["properties"]["id"]:f for f in json.load(open(sys.argv[1]))["features"]}
# Circuit name, country, half width, hill amplitude and curb palette.
layouts=[
("au-1953","Albert Park","AUSTRALIA",7.2,1.2,0xffba29),
("be-1925","Spa-Francorchamps","BELGIUM",7.1,36,0xf73a2c),
("it-1922","Monza","ITALY",7.3,3.2,0xe33a31),
("gb-1948","Silverstone","BRITAIN",7.8,5,0x151b22),
("it-1953","Imola","ITALY",6.4,13,0xe13122),
("br-1940","Interlagos","BRAZIL",7.5,19,0x1e9171),
("hu-1986","Hungaroring","HUNGARY",6.7,12,0xdc473a),
("nl-1948","Zandvoort","NETHERLANDS",6.35,9,0xe83a18),
("de-1927","Nurburgring GP","GERMANY",7.5,12,0xd83326),
("nord","Nordschleife","NURBURGRING",5.65,145,0xcb2117)]
# Full northern loop. Close the 184m gap at the start line, resample and
# filter survey jitter in metres. JJ Ying / VeloViewer segment 5539685.
from bisect import bisect_right
loop=json.load(open(sys.argv[2]))["points"]
arc=[v[3] for v in loop]+[loop[-1][3]+math.dist(loop[-1][:3],loop[0][:3])]
def sample(d):
 d%=arc[-1]
 i=bisect_right(arc,d)-1
 t=(d-arc[i])/(arc[i+1]-arc[i])
 return [(1-t)*a+t*b for a,b in zip(loop[i],loop[(i+1)%len(loop)])]
ring=[]
for j in range(1736):
 a=[sample(j*arc[-1]/1736+k*2.4) for k in range(-6,7)]
 weights=[math.exp(-.5*(i/3.25)**2) for i in range(-6,7)]
 x,h,z,_=[sum(a*b for a,b in zip(col,weights))/sum(weights) for col in zip(*a)]
 ring.append((complex(x,-z),h-306))
data['nord']={'properties':{'length':20832},'bbox':[0]*4,'geometry':{'coordinates':[]}}
print("""#pragma once
// Derived from https://github.com/bacinger/f1-circuits (MIT). See assets/CIRCUITS-LICENSE.txt.
// Rebuild using scripts/import_circuits.py. Endpoints are closed by Road.
struct CircuitInfo { const char *name,*country;float length,width,relief; int kerb; const P *points; int count; };
""")
specs=[]
for j,(key,name,country,width,relief,color) in enumerate(layouts):
 f=data[key]
 x,y,w,h=f['bbox']
 longitude=(x+w)*.5
 latitude=(y+h)*.5
 unit=111195
 projected=[]
 for a,b,*_ in f['geometry']['coordinates']:
  p=complex((a-longitude)*unit*math.cos(math.radians(latitude)),(b-latitude)*unit)
  if not projected or abs(p-projected[-1])>1:projected.append(p)
 if key=="nord":projected=[p[0] for p in ring]
 if abs(projected[-1]-projected[0])<2:projected.pop()
 print(f'const P course{j}[]={{')
 for i,p in enumerate(projected):
  print('P{%.2ff,%.2ff},'%(p.real,p.imag),end='\n' if i%5==4 else '')
 print('\n};')
 specs.append('{"%s","%s",%s,%.2f,%.2f,0x%06x,course%d,int(size(course%d))},'%(name,country,f['properties']['length'],width,relief,color,j,j))
print("const float ringAltitude[]={")
for j,(_,h) in enumerate(ring):
 print("%.2ff,"%h,end="\n" if j%10==9 else "")
print("};")
print('const CircuitInfo circuits[]={\n'+'\n'.join(specs)+'\n};')
print('''constexpr int venueCount=size(circuits), trackCount=RouteCount+venueCount;
constexpr int ringTrack=trackCount-1;
P venueCenter(int i){if(i==9)return P{-13100,12800};return P{-6500.f-3600.f*(i%2),-5400.f+3600.f*(i/2)};}
#include "Elevation.hpp"''')
