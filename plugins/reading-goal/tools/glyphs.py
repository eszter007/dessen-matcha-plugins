# -*- coding: utf-8 -*-
"""Draws every letter the fonts have, in each size the app uses, with Chrome: glyphs.py <out folder>"""
import sys,os,re,json,subprocess,urllib.request
OUT=os.path.abspath(sys.argv[1]); os.makedirs(OUT,exist_ok=True)
CSS='https://fonts.googleapis.com/css2?family='
Z,B='Zen Maru Gothic','Yuji Boku'
def covered(url):
    r=urllib.request.Request(url,headers={'User-Agent':'Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/140.0 Safari/537.36'})
    s=urllib.request.urlopen(r,timeout=30).read().decode(); c=set()
    for u in re.findall(r'unicode-range:\s*([^;]+);',s):
        for p in u.split(','):
            a,_,b=p.strip()[2:].partition('-'); c.update(range(int(a,16),int(b or a,16)+1))
    return sorted(x for x in c if 32<=x<65536 and x not in(0x7f,0xad) and not 0x80<=x<0xa0 and not 0x200b<=x<=0x200f and not 0xd800<=x<0xf900)
cz=covered(CSS+'Zen+Maru+Gothic:wght@700'); cb=covered(CSS+'Yuji+Boku'); A=list(range(32,127))+[0x2019,0x2026]
print('letters',len(cz),len(cb))
FACES=[(Z,900,44,A),(Z,900,32,A),(Z,900,24,cz),(Z,700,20,cz),(Z,700,16,cz if 0 else A+[ord(c) for c in '北海道東関中部西国四九州台湾']),(B,400,60,cb),(B,400,40,cb),(B,400,28,cb)]
JS='''<!doctype html><meta charset="utf-8"><link rel="stylesheet" href="%sZen+Maru+Gothic:wght@700;900&family=Yuji+Boku"><body><pre id="o">wait</pre><script>
const [fam,wt,px,cps]=%s;
(async()=>{ const f=wt+' '+px+'px "'+fam+'"', step=400;
 for(let i=0;i<cps.length;i+=step) await document.fonts.load(f,String.fromCodePoint(...cps.slice(i,i+step)));
 await document.fonts.ready;
 const N=px*2, c=document.createElement('canvas'); c.width=c.height=N; const g=c.getContext('2d',{willReadFrequently:true}); const out=[];
 g.textBaseline='alphabetic'; const ox=px/2|0, oy=px*3/2|0;
 const draw=(font,s)=>{g.fillStyle='#fff';g.fillRect(0,0,N,N);g.fillStyle='#000';g.font=font;g.fillText(s,ox,oy);return g.getImageData(0,0,N,N).data;};
 for(const cp of cps){ const s=String.fromCodePoint(cp);
  g.font=wt+' '+px+'px "'+fam+'",serif'; const a=g.measureText(s).width; const d=draw(g.font,s);
  if(cp>126 && cp<0x2e80){ g.font=wt+' '+px+'px "'+fam+'",monospace'; const b=g.measureText(s).width; if(Math.abs(a-b)>.01) continue; const e=draw(g.font,s); let same=true; for(let k=0;k<d.length;k+=4) if(d[k]!=e[k]){same=false;break;} if(!same) continue; draw(wt+' '+px+'px "'+fam+'",serif',s); }
  let x0=N,x1=-1,y0=N,y1=-1; for(let y=0;y<N;y++) for(let x=0;x<N;x++) if(d[(y*N+x)*4]<128){ if(x<x0)x0=x; if(x>x1)x1=x; if(y<y0)y0=y; if(y>y1)y1=y; }
  if(x1<0){ out.push([cp,0,0,0,0,Math.round(a),'']); continue; }
  const w=x1-x0+1,h=y1-y0+1; let r=''; for(let y=y0;y<=y1;y++) for(let x=x0;x<=x1;x+=8){ let v=0; for(let b=0;b<8;b++) if(x+b<=x1 && d[(y*N+x+b)*4]<128) v|=128>>b; r+=(v<16?'0':'')+v.toString(16); }
  out.push([cp,w,h,x0-ox,y0-oy,Math.round(a),r]); }
 document.getElementById('o').textContent='OK'+JSON.stringify(out); })();
</script>'''
def start(k):
    f,w,p,c=FACES[k]; h=f'{OUT}/face{k}.html'; open(h,'w',encoding='utf-8').write(JS%(CSS,json.dumps([f,w,p,c])))
    return subprocess.Popen(['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome','--headless=new',f'--user-data-dir={OUT}/chr{k}','--timeout=110000','--virtual-time-budget=100000','--dump-dom','file://'+h],stdout=open(f'{OUT}/face{k}.dom','wb'),stderr=subprocess.DEVNULL)
for grp in((0,1,2,4),(3,5),(6,7)):
    for p in [start(k) for k in grp]: p.wait()
for k in range(len(FACES)):
    s=open(f'{OUT}/face{k}.dom',encoding='utf-8').read(); m=re.search(r'<pre id="o">OK(.*?)</pre>',s,re.S); assert m,('face',k,s[-300:])
    v=json.loads(m.group(1)); json.dump(v,open(f'{OUT}/face{k}.json','w')); print(k,FACES[k][:3],len(v),'of',len(FACES[k][3]),sum(len(x[6])//2 for x in v),'bytes')
