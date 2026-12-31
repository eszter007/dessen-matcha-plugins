# -*- coding: utf-8 -*-
"""Packs art/ into one file: pack.py <design folder> <art folder> <art.bin> <src/art.rs>
art.bin, little endian: "RGA2", then what art.rs names. Pictures are 1-bit rows, set bit = ink.
A letter: u8 w, u8 h, i8 left, i8 top, u8 advance, rows. Per face 65536 x u32: where the letter is, 0 = none."""
import sys,json,re,struct
from PIL import Image,ImageChops
D,A,OUT,RS=sys.argv[1:]
b=bytearray(b'RGA2'+bytes(12)); rs=['// Made by tools/pack.py. Do not edit.','pub struct Pic { pub at: u32, pub w: i32, pub h: i32 }']
def add(d): 
    at=len(b); b.extend(d); return at
def bits(f): im=Image.open(f).convert('L').point(lambda v:255 if v<128 else 0).convert('1'); return im.size,im.tobytes()
def pic(name,f):
    (w,h),d=bits(f); rs.append(f'pub const {name}: Pic = Pic {{ at: {add(d)}, w: {w}, h: {h} }};')
import glob,os
for f in sorted(glob.glob(A+'/ui_*.png')): pic(os.path.basename(f)[3:-4].upper(),f)
for n in 'cloth spine label label_fill circle circle_fill'.split(): pic(n.upper(),f'{A}/{n}.png')
def series(name,files):
    at=len(b); z=None
    for f in files:
        s,d=bits(f); assert z in(None,s); z=s; b.extend(d)
    rs.append(f'pub const {name}: Pic = Pic {{ at: {at}, w: {z[0]}, h: {z[1]} }}; // {len(files)} in a row')
series('DAY_L',[f'{A}/d{k}_324.png' for k in range(7)])
for px,n in((112,'M'),(52,'S')): series('DAY_'+n,[f'{A}/d{k}_{px}.png' for k in range(8)]); series('PALE_'+n,[f'{A}/p{k}_{px}.png' for k in range(8)])
J=json.load(open(D+'/../ekisite/final.json',encoding='utf-8')); N=len(J)
for px in(368,280,186,100,56): series(f'STAMP_{px}',[f'{A}/s{k}_{px}.png' for k in range(N)])
REG=[('Hokkaido','北海道'),('Tohoku','東北'),('Kanto','関東'),('Chubu','中部'),('Kansai','関西'),('Chugoku','中国'),('Shikoku','四国'),('Kyushu','九州'),('Taiwan','台湾')]; RN=[r[0] for r in REG]
cut=lambda s:re.sub(r'\s*[（(].*?[)）]','',s).strip()
at=len(b); names=[]
for e in J:
    en=re.split(r' Station\b',cut(e['en']))[0].encode(); ja=re.split(r'駅(?=\s|$)',cut(e['name']))[0].replace('とうきょう','東京').strip().encode(); assert len(en)<=31 and len(ja)<=31,(en,ja)
    b.extend(struct.pack('<B31s32s',RN.index(e['region']),en,ja)); names.append(ja.decode())
reg=[RN.index(e['region']) for e in J]; assert reg==sorted(reg)
rs+=[f'pub const STAMPS: usize = {N};',f'pub const NAMES: u32 = {at}; // 64 bytes each: region, English, Japanese',
 'pub const REGIONS: [(&str, &str, u8, u8); 9] = ['+', '.join(f'("{e}", "{j}", {reg.index(k)}, {reg.count(k)})' for k,(e,j) in enumerate(REG))+']; // first stamp, how many']
def jis(c):
    if c<0x2e80: return True
    try: chr(c).encode('cp932'); return True
    except UnicodeEncodeError: return False
FN=['T44','T32','T24','T20','T16','B60','B40','B28']; big=0; have={}
faces=[]
for k,n in enumerate(FN):
    m={}
    for cp,w,h,l,t,a,r in json.load(open(f'{A}/fonts/face{k}.json')):
        if jis(cp): m[cp]=struct.pack('<BBbbB',w,h,l,t,min(a,255))+bytes.fromhex(r); big=max(big,len(m[cp]))
    faces.append(m); have[n]=set(m)
slots=[]
for m in faces:
    z=max(len(m[c]) for c in range(32,127)); slots.append((len(b),z))
    for c in range(32,127): b.extend(m[c].ljust(z,b'\0'))
rs.append('pub const ASCII: [(u32, u32); 8] = ['+', '.join('(%d, %d)'%x for x in slots)+']; // the letters 32 to 126: where, bytes each')
tabs=[]
for m in faces:
    t=[0]*65536
    for cp in sorted(m): t[cp]=add(m[cp])
    tabs.append(t)
b.extend(bytes(-len(b)%4)); at=len(b)
for t in tabs: b.extend(struct.pack('<65536I',*t))
rs+=[f'pub const GLYPH_TABLES: u32 = {at};',f'pub const GLYPH_MAX: usize = {big};']+[f'pub const {n}: u8 = {k};' for k,n in enumerate(FN)]
for ja in names: assert set(map(ord,ja))<=have['B40']&have['T20'],ja
open(OUT,'wb').write(b); open(RS,'w',encoding='utf-8').write('\n'.join(rs)+'\n'); print(len(b),'bytes; letters',{n:len(v) for n,v in have.items()},'largest letter',big)
