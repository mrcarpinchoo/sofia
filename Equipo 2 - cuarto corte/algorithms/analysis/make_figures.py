from pathlib import Path
import math,json
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Polygon, Circle
from sexp import parse,find,prop
ROOT=Path(__file__).resolve().parents[2]  # project folder (Corte 4 layout)
OUT=ROOT/'figures'
plt.rcParams.update({'font.size':9,'font.family':'DejaVu Sans','pdf.fonttype':42})
# Analytical geometry from the present interface convention.
fig,(ax,bx)=plt.subplots(2,1,figsize=(3.45,4.8),gridspec_kw={'height_ratios':[1.4,1]})
k=1
for r,n in enumerate([3,4,5,4]):
 for j in range(n):
  x=135*(j-(n-1)/2); y=(26/16-r)*135*math.sqrt(3)/2
  a=np.arange(6)*math.pi/3+math.pi/6
  ax.add_patch(Polygon(np.array([x+56.94*np.cos(a),y+56.94*np.sin(a)]).T,facecolor='#e7eff7',edgecolor='#1e4770',lw=.8))
  ax.text(x,y,str(k),ha='center',va='center',fontsize=8);k+=1
ax.set(xlim=(-345,345),ylim=(-245,270),aspect='equal',xlabel='x (mm)',ylabel='y (mm)')
ax.spines[['top','right']].set_visible(False)
bx.plot([0,0],[0,60],color='#4d5660',lw=3)
bx.plot([0,42],[60,151],color='#1e4770',lw=3)
bx.scatter([0,0,42],[0,60,151],color='#1e4770',s=20)
bx.annotate('Target p',(70,212),(88,200),arrowprops={'arrowstyle':'->'},fontsize=8)
bx.plot([42,70],[151,212],'--',color='#408f87')
bx.text(-6,0,'base',ha='right'); bx.text(-6,60,'pivot o2',ha='right');bx.text(48,151,'center o3')
bx.text(5,25,'h = 60 mm',fontsize=8);bx.text(33,92,'L = 100 mm',rotation=65,fontsize=8)
bx.set(xlim=(-70,170),ylim=(-10,235),aspect='equal');bx.axis('off')
fig.tight_layout();fig.savefig(OUT/'geometry.pdf');plt.close(fig)
# New conservative clearance calculation.
R=math.hypot(98.62/math.sqrt(3)+1,4.5)
def bound(a):return 135-200*np.sin(np.sqrt(2)*np.deg2rad(a))-2*R
a=np.linspace(0,5,201)
fig,ax=plt.subplots(figsize=(3.45,2.35))
ax.plot(a,bound(a),color='#1e4770',lw=1.7,label='Clearance lower bound')
ax.axhline(2,color='#aa4b2f',ls='--',lw=1,label='2 mm criterion')
ax.scatter([3],[bound(3)],color='#1b7f65',zorder=5)
ax.annotate('3 degrees: 3.98 mm',(3,bound(3)),(0.35,6),arrowprops={'arrowstyle':'->','color':'#1b7f65'},fontsize=8)
ax.set(xlabel='Heart amplitude A (degrees)',ylabel='Clearance bound (mm)',xlim=(0,5))
ax.spines[['top','right']].set_visible(False);ax.grid(alpha=.16);ax.legend(fontsize=7,loc='upper right');fig.tight_layout();fig.savefig(OUT/'heart_bound.pdf');plt.close(fig)
(ROOT/'documents/supplementary/heart_bound.json').write_text(json.dumps({'evidence':'analytical sufficient bound, not physical measurement','pitch_mm':135,'link_mm':100,'across_flats_mm':98.62,'radial_allowance_mm':1,'axial_allowance_mm':4.5,'R_mm':R,'proposed_amplitude_deg':3,'bound_mm':float(bound(3)),'amplitude_max_for_2mm_deg':math.degrees(math.asin((135-2*R-2)/200))/math.sqrt(2)},indent=2))
# Geometry redraw from KiCad. Both copper layers projected onto board plane.
fig,axes=plt.subplots(1,2,figsize=(7.1,4.2))
paths=[ROOT/'cads/baseline/SOFIA.kicad_pcb',ROOT/'cads/redesign/SOFIA.kicad_pcb']
colors={'GND':'#54968b','+5V_SERVOS':'#bd5647','+3V3':'#bc9337'}
for ax,path,title in zip(axes,paths,['(a) Original routing','(b) Revised routing']):
 pcb=parse(path.read_text());nets={int(n[1]):n[2] for n in find(pcb,'net')}
 coords=[]
 for z in find(pcb,'zone'):
  net=find(z,'net_name');name=net[0][1] if net else nets.get(int(find(z,'net')[0][1]),'')
  for filled in find(z,'filled_polygon'):
   pts=find(filled,'pts')
   if pts:
    xy=np.array([[float(t[1]),float(t[2])] for t in find(pts[0],'xy')]);
    if len(xy)>2:ax.add_patch(Polygon(xy,facecolor=colors.get(name,'#657eaa'),alpha=.20,lw=0))
 for s in find(pcb,'segment'):
  st=find(s,'start')[0];en=find(s,'end')[0];w=float(find(s,'width')[0][1]);net=nets.get(int(find(s,'net')[0][1]),'')
  x=[float(st[1]),float(en[1])];y=[float(st[2]),float(en[2])];coords.extend(zip(x,y))
  ax.plot(x,y,color=colors.get(net,'#5674a0'),lw=max(.5,w*1.5),solid_capstyle='round')
 for fp in find(pcb,'footprint'):
  at=find(fp,'at')[0];x,y=float(at[1]),float(at[2]);ang=math.radians(float(at[3]) if len(at)>3 else 0)
  ref=prop(fp,'Reference')
  for pad in find(fp,'pad'):
   pa=find(pad,'at')[0];px,py=float(pa[1]),float(pa[2]);xx=x+px*math.cos(ang)+py*math.sin(ang);yy=y-px*math.sin(ang)+py*math.cos(ang)
   ax.add_patch(Circle((xx,yy),.8,facecolor='white',edgecolor='#333',lw=.4));coords.append((xx,yy))
  ax.text(x+2,y-3,ref,fontsize=8,fontweight='bold',bbox={'facecolor':'white','alpha':.85,'edgecolor':'none','pad':1})
 for gr in find(pcb,'gr_rect'):
  layer=find(gr,'layer')
  if layer and layer[0][1]=='Edge.Cuts':
   st=find(gr,'start')[0];en=find(gr,'end')[0];x0,y0=float(st[1]),float(st[2]);x1,y1=float(en[1]),float(en[2]);ax.plot([x0,x1,x1,x0,x0],[y0,y0,y1,y1,y0],color='#333',lw=.8);coords.extend([(x0,y0),(x1,y1)])
 xy=np.array(coords);ax.set_xlim(xy[:,0].min()-5,xy[:,0].max()+5);ax.set_ylim(xy[:,1].max()+5,xy[:,1].min()-5);ax.set_aspect('equal');ax.set_title(title,fontsize=10);ax.set_xlabel('x (mm)');ax.set_ylabel('y (mm)');ax.spines[['top','right']].set_visible(False)
fig.text(.5,.015,'Red: actuator supply   |   Green: ground   |   Blue: signals   |   Yellow: logic supply',ha='center',fontsize=8)
fig.tight_layout(rect=[0,.04,1,1]);fig.savefig(OUT/'pcb_comparison.pdf');plt.close(fig)
# Readable redraw of selected archived filter curves (stored every other 120 Hz sample).
dat=json.loads((ROOT/'documents/supplementary/corte2_results/filter_responses.json').read_text())
fig,ax=plt.subplots(figsize=(3.45,2.5))
for name,label in [('median','Median'),('rate','Slew limit'),('ema','EMA'),('butter','Butterworth'),('scurve','Quintic')]:
 y=np.array(dat['series'][name]);t=(1+2*np.arange(len(y)))*dat['dt_s'];ax.plot(t,y,label=label,lw=1.25)
ax.set(xlim=(0,1.6),ylim=(0,11),xlabel='Time (s)',ylabel='Command angle (degrees)')
ax.grid(alpha=.16);ax.spines[['top','right']].set_visible(False);ax.legend(fontsize=7,loc='lower right');fig.tight_layout();fig.savefig(OUT/'filter_steps.pdf');plt.close(fig)
