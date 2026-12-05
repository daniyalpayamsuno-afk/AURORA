from pathlib import Path
import math,random,colorsys,json
import subprocess
from xml.sax.saxutils import escape
root=Path(__file__).resolve().parents[1]
out=root/'design'/'masters';out.mkdir(exist_ok=True)
rng=random.Random(384)
def svg(w,h,body):return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">{body}</svg>'
def rect(x,y,w,h,r,c,s='none'):return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" stroke="{s}"/>'
def circle(x,y,r,c,s='none'):return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="{s}"/>'
def text(x,y,t,n=23,c='#1a1b22',anchor='middle'):return f'<text x="{x}" y="{y}" text-anchor="{anchor}" fill="{c}" font-family="DejaVu Sans,sans-serif" font-size="{n}">{escape(t)}</text>'
def line(x,y,x2,y2,c,w=1):return f'<path d="M{x} {y}L{x2} {y2}" stroke="{c}" stroke-width="{w}"/>'
def group(x,y,s):return f'<g transform="translate({x} {y})">{s}</g>'
def grad(name,colors):
 return f'<linearGradient id="{name}" x2="0.88" y2="1">'+''.join(f'<stop offset="{i/(len(colors)-1):.3f}" stop-color="{c}"/>' for i,c in enumerate(colors))+'</linearGradient>'
defs='<defs>'+grad('metal',['#eeeef2','#c0c2ca','#e2e2e8','#b6bac1','#f4f3f5'])+grad('edge',['#fff','#929398','#555964','#ddd'])+grad('key',['#42474d','#11141a'])+'</defs>'
assets={}
def asset(name,w,h,body):
 assets[name]=(w,h,body);(out/(name+'.svg')).write_text(svg(w,h,defs+body))
plate=rect(2,2,1532,956,24,'url(#metal)','#8c8f99')
for i in range(1400):
 y=rng.uniform(8,950);x=rng.uniform(9,1480);plate+=f'<path d="M{x:.1f} {y:.1f}h{min(1525-x,rng.uniform(20,240)):.1f}" stroke="white" opacity=".14" stroke-width=".65"/>'
plate+=line(8,84,1528,84,'#797c85',2)+line(441,453,1512,453,'#999ba2')+line(285,724,1508,724,'#979aa2')
for x in [24,1510]:
 for y in [113,913]:plate+=circle(x,y,11,'url(#edge)','#85858a')+circle(x,y,6,'#535460')+line(x-4,y-4,x+4,y+4,'#191a21',2)
asset('housing',1536,960,plate)
asset('wordmark',525,55,text(12,40,'D.A PRODUCTION — AURORA',30,anchor='start'))
asset('edition',147,52,text(74,38,'P R I S M',27))
asset('scope',1046,338,rect(1,1,1044,336,19,'url(#edge)')+rect(5,5,1036,328,16,'#111522','#bbb9c9'))
def polar(a,r):return (220+r*math.cos(a),244+r*math.sin(a))
rings=[]
for j,(rad,ys) in enumerate([(217,1.08),(190,1.12),(159,1.04)]):
 rings.append([(x,244+(y-244)*ys) for x,y in [polar(2*math.pi*i/18+.12*j,rad+rng.uniform(-7,7)) for i in range(18)]])
gem=''
for j in range(2):
 for i in range(18):
  k=(i+1)%18
  for tri in [[rings[j][i],rings[j][k],rings[j+1][i]],[rings[j][k],rings[j+1][k],rings[j+1][i]]]:
   col=colorsys.hsv_to_rgb((.48+.38*math.sin(i*1.1)+rng.uniform(-.13,.13))%1,rng.uniform(.15,.55),rng.uniform(.8,1))
   rgb='#'+''.join(f'{round(v*255):02x}' for v in col)
   gem+='<polygon points="'+' '.join(f'{x:.2f},{y:.2f}' for x,y in tri)+f'" fill="{rgb}" stroke="white" stroke-opacity=".6"/>'
asset('prism-collar',442,490,gem)
cap=circle(100,100,98,'url(#edge)','#575862')+circle(100,100,92,'url(#metal)')
for i in range(180):
 a=2*math.pi*i/180;b=a+.035;v=int(173+42*(.5+.5*math.cos(2*a+1.6))**4)
 cap+=f'<path d="M100 100 L{100+88*math.cos(a):.3f} {100+88*math.sin(a):.3f} A88 88 0 0 1 {100+88*math.cos(b):.3f} {100+88*math.sin(b):.3f} Z" fill="rgb({v},{v},{v+3})"/>'
asset('brushed-cap',200,200,cap);asset('pointer',200,200,line(100,12,100,40,'#262831',4))
for n,w,s in [('freeze-off',166,'○    OFF'),('freeze-on',166,'ON    ●'),('motion-menu',244,'Organic    ▾'),('preset',455,'‹     PRISM — Six-Layer Drift     ▾'),('bypass-off',156,'BYPASS   ○'),('bypass-on',156,'BYPASS   ●')]:
 asset(n,w,44,rect(1,1,w-2,42,10,'url(#key)','#838691')+text(w/2,30,s,18,'#f3f3f6'))
controls=[('Glow',230,380,145,'65%','#b985ff',.65),('Drift Rate',545,584,58,'0.32 Hz','#b985ff',.32),('Drift Depth',748,584,58,'68%','#41deda',.68),('Color',994,584,58,'58%','#f18cd4',.58),('Diffusion',1187,584,58,'48%','#ffc56b',.48),('Width',1407,584,58,'82%','#767cff',.82),('Layer Count',427,826,53,'6','#bd84fa',1),('Mix',1340,826,53,'55%','#f18cd4',.55)]
def place(n,x,y,scale=1):return group(x,y,f'<g transform="scale({scale})">{assets[n][2]}</g>')
def assembled(ext):
 s=place('housing',0,0)+place('wordmark',61,14)+place('edition',623,16)+place('preset',805,23)+place('bypass-on' if ext else 'bypass-off',1304,22)+place('scope',450,109)+place('prism-collar',12,137)
 colors=['#5ce9ff','#ce82ff','#ffc574','#68ebbd','#678bff','#ca83ff']
 for i,col in enumerate(colors):
  y=165+i*46;s+=text(489,y+5,str(i+1),16,'#c7c9d5')
  for l in range(14):
   pts=[]
   for j in range(150):
    t=j/149;x=515+965*t;yy=y+8*math.sin(11*t+i+2*t*t)+4*math.sin(25*t+i*.7+l*.19)+3*math.sin(t*16+l*.47)
    pts.append(f'{x:.1f},{yy:.1f}')
   s+='<polyline points="'+' '.join(pts)+f'" fill="none" stroke="{col}" stroke-width=".9" opacity=".48"/>'
 for name,x,y,r,val,col,f in controls:
  f=1 if ext else f
  s+=place('brushed-cap',x-r,y-r,r/100)
  ang=-140+280*f;a=math.radians(ang-90);start=math.radians(130)
  s+=f'<path d="M{x+r*1.04*math.cos(start)} {y+r*1.04*math.sin(start)} A{r*1.04} {r*1.04} 0 {int(f*280>180)} 1 {x+r*1.04*math.cos(a)} {y+r*1.04*math.sin(a)}" fill="none" stroke="{col}" stroke-width="5"/>'
  s+=f'<g transform="rotate({ang} {x} {y})">'+place('pointer',x-r,y-r,r/100)+'</g>'
  s+=text(x,y-16 if name=='Glow' else y-r-32,name.upper(),23)
  s+=text(x,y+36 if name=='Glow' else y+r+43,({'Layer Count':'6','Drift Rate':'2.00 Hz'}.get(name,'100%') if ext else val),38 if name=='Glow' else 24)
 s+=text(703,777,'MOTION SHAPE')+place('motion-menu',581,805)+text(1033,777,'FREEZE')+place('freeze-on' if ext else 'freeze-off',950,805)
 return svg(1536,960,defs+s)
for ext,name in [(False,'assembled'),(True,'extreme')]:
 s=assembled(ext);(root/'design'/(name+'.svg')).write_text(s);subprocess.run(['inkscape',str(root/'design'/(name+'.svg')),'--export-width=2304','--export-height=1440','--export-filename='+str(root/'design'/(name+'.png'))],check=True)
layout=dict(canvas=[1536,960],rotaries=[dict(id=n.lower().replace(' ','_'),pivot=[x,y],radius=r,reference=v,accent=c,sweep=[-140,140]) for n,x,y,r,v,c,f in controls],motion_shape=dict(rect=[581,805,244,44],value='Organic'),freeze=dict(rect=[950,805,166,44],value=False),scope=dict(rect=[450,109,1046,338],activeLayers=6))
(root/'layout.json').write_text(json.dumps(layout,indent=2))
