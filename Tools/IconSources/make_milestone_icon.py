# Draws the Road Maker milestone icon (a white glyph like the game's HUB icons): a curved road in isometric view,
# lane lines cut out, the slab's side dimmer. Run with Python 3 + Pillow.
import os
from PIL import Image, ImageDraw
import math
S=2048
def proj(x,y,z=0.0):
    a=math.radians(270); x,y=x*math.cos(a)-y*math.sin(a), x*math.sin(a)+y*math.cos(a)
    return ((x-y)*math.cos(math.radians(30)), (x+y)*math.sin(math.radians(30)) - z)
R0,R1=1.0,2.0; TH=0.16
def arc(r,a0=0,a1=90,n=120,z=0.0):
    return [proj(r*math.cos(math.radians(a0+(a1-a0)*i/n)), r*math.sin(math.radians(a0+(a1-a0)*i/n)), z) for i in range(n+1)]
top=arc(R1)+arc(R0)[::-1]
# side: the outer rim face and the end face at angle 0 that face the viewer
outer_side=arc(R1)+[ (p[0],p[1]+TH) for p in arc(R1)[::-1]]
end0=[proj(R0,0),proj(R1,0),(proj(R1,0)[0],proj(R1,0)[1]+TH),(proj(R0,0)[0],proj(R0,0)[1]+TH)]
polys=[('side',outer_side),('side',end0),('top',top)]
lines=[]
def band(rc,w,a0,a1):
    return arc(rc+w/2,a0,a1,40)+arc(rc-w/2,a0,a1,40)[::-1]
LW=0.07
lines.append(band(R0+0.13,LW,0,90))
lines.append(band(R1-0.13,LW,0,90))
n=9
for i in range(n):
    a0=90*i/n+90/n*0.25; a1=a0+90/n*0.5
    lines.append(band((R0+R1)/2,LW,a0,a1))
allp=[p for _,pl in polys for p in pl]
minx=min(p[0] for p in allp); maxx=max(p[0] for p in allp); miny=min(p[1] for p in allp); maxy=max(p[1] for p in allp)
sc=S/max(maxx-minx,maxy-miny)
ox=(S-(maxx-minx)*sc)/2; oy=(S-(maxy-miny)*sc)/2
def T(pl): return [((x-minx)*sc+ox,(y-miny)*sc+oy) for x,y in pl]
img=Image.new('RGBA',(S,S),(255,255,255,0)); d=ImageDraw.Draw(img)
for kind,pl in polys:
    d.polygon(T(pl),fill=(255,255,255,165 if kind=='side' else 255))
for pl in lines:
    d.polygon(T(pl),fill=(255,255,255,0))
img=img.resize((512,512),Image.LANCZOS)
img.save(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Icons', 'T_Icon_Schematic_RoadMaker.png'))
