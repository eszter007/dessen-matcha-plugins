# -*- coding: utf-8 -*-
"""Draws the design's frames, weekday stamps, fabric and station stamps as 1-bit pictures in art/.
Runs in the design folder: ui_art.py <design folder> <out folder>"""
import os,sys,re,math,json,random,subprocess,io,contextlib
D,OUTD=sys.argv[1],os.path.abspath(sys.argv[2]); os.chdir(D); os.makedirs(OUTD,exist_ok=True); sys.path.insert(0,'.')
CH='/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
from PIL import Image,ImageDraw,ImageFilter,ImageChops
def shot(html,w,h,name,scale=1):
    p=f'{OUTD}/{name}.html'; open(p,'w',encoding='utf-8').write(html)
    subprocess.run([CH,'--headless=new',f'--user-data-dir={OUTD}/chr_{name}','--hide-scrollbars',f'--window-size={max(w,500)},{h}',f'--force-device-scale-factor={scale}',f'--screenshot={OUTD}/{name}.png','file://'+p],capture_output=True)
    return Image.open(f'{OUTD}/{name}.png').convert('RGB')
# --- frames, from the design script
g=open('gen21.py',encoding='utf-8').read(); g=g[:g.index('# 1 card')].replace("'p21/'","'p22/'")
os.makedirs('p22/project',exist_ok=True)
with contextlib.redirect_stdout(io.StringIO()): exec(g)
CI=lambda cx,cy,r,f='none',w=4:f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{f}" stroke="#000" stroke-width="{w}"></circle>'
L=lambda d,w:f'<path d="{d}" fill="none" stroke="#000" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"></path>'
card='<rect x="6" y="6" width="416" height="444" rx="24" fill="none" stroke="#000" stroke-width="4"></rect>'+dot('M144.7 20V438M20 154H412M20 302H412')+dot('M283.3 20V292')
line=L('M16 16V592',6)+''.join(CI(16,16+72*k,12,'#fff',5) for k in range(9))
icon=lambda d:f'<g transform="translate(1 1) scale(1.25)" fill="none" stroke="#000" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">{d}</g>'
UI=[('card',428,456,card,5),('ticket',428,212,ticket(6,6,416,200,18),5),('ticket2',428,176,ticket(6,6,416,164)+dot('M286 20V158'),5),
('button',296,76,'<rect x="8" y="8" width="280" height="60" rx="30"></rect>',5),
('back',32,32,L('M28 16H5M14 6L4 16L14 26',3.6),2),('left',32,32,L('M20 6L10 16L20 26',3.4),2),('right',32,32,L('M12 6L22 16L12 26',3.4),2),
('minus',64,64,CI(32,32,27,'none',4.5)+L('M22 32H42',4.5),4),('plus',64,64,CI(32,32,27,'none',4.5)+L('M22 32H42M32 22V42',4.5),4),
('day_on',56,56,CI(28,28,25,'#000',1),4),('day_off',56,56,CI(28,28,24,'none',3),4),
('cal',32,32,icon(CAL),1.5),('stp',32,32,icon(STP),1.5),('book',32,32,icon(BOOK),1.5),
('thin',416,12,L('M2 6H414',2),4),('thick',416,20,L('M5 10H411',8),5),('line',32,608,line,5),
('pill',384,76,'<rect x="4" y="4" width="376" height="68" rx="34" fill="none" stroke="#000" stroke-width="4"></rect>',5),
('ring',190,190,dot('M5 95A90 90 0 1 1 185 95A90 90 0 1 1 5 95',4),2),('ring_s',56,56,dot('M3 28A25 25 0 1 1 53 28A25 25 0 1 1 3 28'),1),
('under',80,14,L('M5 7H75',6),4),('dash',26,10,L('M4 5H22',3.5),2),('rule',416,10,L('M2 5H414',3),4),('bullet',16,16,CI(8,8,5,'#000',1),2),
('row',464,128,'<rect x="4" y="4" width="456" height="120" rx="28" fill="none" stroke="#000" stroke-width="4"></rect>',5)]
h='<style>body{margin:0;background:#fff}svg{position:absolute}</style>'; y=0; pos={}
for k,(n,w,H,b,sc) in enumerate(UI):
    hole=-99 if n in('thin','back','left','right','cal','stp','book','rule','dash','bullet','line') else -2.9
    f=flt('f%d'%k,w,H,sc,3+k); f=re.sub(r'14 0 0 0 -2\.9','0 0 0 0 1',f) if hole<-9 else f
    h+=f'<svg style="left:0;top:{y}px" width="{w}" height="{H}" viewBox="0 0 {w} {H}"><defs>{f}</defs><g filter="url(#f{k})">{b}</g></svg>'; pos[n]=(y,w,H); y+=H+4
im=shot(h,500,y,'ui').convert('L').point(lambda v:0 if v<128 else 255)
for n,(yy,w,H) in pos.items(): im.crop((0,yy,w,yy+H)).convert('1').save(f'{OUTD}/ui_{n}.png')
# --- fabric, 560 x 1040: the design's flowers, repeated every 552 down, and some more on the right
s=open('cover21.py',encoding='utf-8').read(); W0,H0=560,1040
s=s[:s.index('full=Image')].replace('X=414','X=560').replace('800','%d'%H0).replace('2400','%d'%(H0*3)).replace('range(-1,6)','range(-1,8)').replace('--window-size=500','--window-size=560').replace('day/cv.','day/cx.')
m=re.search(r'\nF=\[.*?\]\n',s,re.S); ns={}; exec(m.group(0).strip(),ns)
base=[f for f in ns['F'] if 0<=f[1]<552 or f[1]<0]+[(536,60,70,'g'),(500,250,50,'g'),(468,560-552,50,'g'),(530,372,66,'w'),(470,98,34,'o'),(452,160,30,'w'),(545,190,44,'o'),(468,340,30,'w'),(505,470,42,'o'),(548,505,34,'w')]
seen=[]
for k in range(0,3):
    for (x,yy,R,c) in base:
        q=(x,yy+552*k,R,c)
        if q[1]<H0+90 and not any(abs(q[0]-a)<12 and abs(q[1]-b)<12 for a,b,_,_ in seen): seen.append(q)
o_={'g':0,'o':1,'w':2}; seen.sort(key=lambda f:(o_[f[3]],-f[2]))
s=s.replace(m.group(0),'\nF=%r\n'%seen); exec(s); o.convert('1').save(f'{OUTD}/cloth.png')
# --- spine, 66 x 1040, and the label and back circle (white shape + ink)
s=open('cover19.py',encoding='utf-8').read(); s=s[s.index('# spine'):s.index("ImageDraw.Draw(O)")]
s=s.replace('800','%d'%H0).replace('805','1045').replace('(130,310,490,670)','(130,310,490,670,850,1030)').replace('nz(8,14,0)','nz(8,18,0)')
O=Image.new('L',(480,H0),255); o=O.load(); X=414; exec(s); ImageDraw.Draw(O).rectangle([411,0,414,H0],fill=0); O.crop((411,0,480,H0)).convert('1').save(f'{OUTD}/spine.png')
s=open('cover23.py',encoding='utf-8').read(); s=s.replace("Image.open('eki/art18/clothcover4.png').convert('L')","Image.new('L',(480,800),255)"); s=s[:s.index('for P,s,pa')]; exec(s)
for nme,P,sd,bx in(('label',box,1.0,(14,18,118,470)),('circle',cir,2.0,(16,708,88,780))):
    mk,k=ring(P,sd); ink_=Image.new('L',(480,800),255); io_=ink_.load(); kk=k.load()
    for yy in range(800):
        for x in range(125):
            if kk[x,yy]<235 and kk[x,yy]+(n[x,yy]-128)*1.3<128: io_[x,yy]=0
    ink_.crop(bx).convert('1').save(f'{OUTD}/{nme}.png'); ImageChops.invert(mk).crop(bx).convert('1').save(f'{OUTD}/{nme}_fill.png')
# --- weekday stamps and station stamps
s=open('art11.py',encoding='utf-8').read()
with contextlib.redirect_stdout(io.StringIO()): exec(s[:s.index('def card')])
for k in range(8):
    for px in(112,52):
        q=day(k,px); q.convert('1').save(f'{OUTD}/d{k}_{px}.png'); half(q,0).convert('1').save(f'{OUTD}/p{k}_{px}.png')
    if k<7: rot(day(k,324),-4).convert('1').save(f'{OUTD}/d{k}_324.png')
J=json.load(open('../ekisite/final.json',encoding='utf-8'))
for k,e in enumerate(J):
    i=e['i']
    for px,a in((368,(-4,3,0)[k%3]),(280,0),(186,4 if k%2 else -4),(100,0),(56,0)):
        q=S(i,px,a) if a else S(i,px); assert q.size==(px,px),(i,q.size); q.convert('1').save(f'{OUTD}/s{k}_{px}.png')
print('ui',len(UI),'stamps',len(J))
