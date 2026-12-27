"""Іконки SVG і шрифт інтерфейсу: assets/icons, assets/fonts. Потрібні вихідні файли з архіву interfeis.zip."""
import os,sys,re
UI=os.environ.get('GAME_ART','/home/claude/ui'); R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); R=os.path.abspath(R)
sys.path.insert(0,UI); os.chdir(UI)
from export import ICONS
from smooth import BONE,DIM,K
from fontTools.ttLib import TTFont
def save(n,body,v=34):
    body=re.sub(r' paint-order="stroke"','',body); body=re.sub(r' filter="[^"]*"','',body)
    body=re.sub(r'<(linear|radial)Gradient[^>]*>',lambda m:re.sub(r' (x1|y1|x2|y2|cx|cy|r)="([-\d.]+)"',lambda q:f' {q[1]}="{float(q[2])*100:g}%"',m[0]),body)
    open(f'{R}/assets/icons/{n}.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{2*v}" height="{2*v}" viewBox="{-v} {-v} {2*v} {2*v}">{body}</svg>\n')
for f,n,fn in ICONS:
    if f.startswith('sertse'):
        import smooth; b=smooth.heart(1 if f=='sertse' else 0); m=re.search(r'<path d="(M0 8\.5[^"]*)"[^>]*/>',b); d=m[1]
        fill=re.search(r'fill="(url[^"]*)"',m[0])[1]; b=b.replace(m[0],f'<path d="{d}" fill="{K}" stroke="{K}" stroke-width="2.2" stroke-linejoin="round"/><path d="{d}" fill="{fill}"/>'); save(f,b,14)
    else: save(f,fn())
W='#ffffff'
L=lambda d,w:f'<path d="{d}" fill="none" stroke="{W}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
save('strilka',L('M-6.5 3.25L0 -3.25L6.5 3.25',3.6),12)
save('ryvok1',L('M-9 -8.5L-1 0L-9 8.5',3.8),14); save('ryvok2',L('M1.5 -8.5L9.5 0L1.5 8.5',3.8),14)
save('khrest',L('M-7.5 -7.5L7.5 7.5M7.5 -7.5L-7.5 7.5',3.4),12)
save('pauza',f'<rect x="-7.6" y="-8.5" width="5.6" height="17" rx="1.8" fill="{W}"/><rect x="2" y="-8.5" width="5.6" height="17" rx="1.8" fill="{W}"/>',12)
save('misiats','<circle cx="0" cy="0" r="9" fill="#38415f"/><path d="M3.5 -8.3A9 9 0 1 0 8.3 3.5A7.6 7.6 0 0 1 3.5 -8.3Z" fill="#f3ecdc"/>',12)
save('sontse','<circle r="5.4" fill="#ffd58a"/>'+''.join(f'<path d="M0 -8.2V-10" stroke="#ffd58a" stroke-width="2" stroke-linecap="round" transform="rotate({a})"/>' for a in range(0,360,45)),12)
# ---- зброя, якої не було серед іконок
import screens as X
from smooth import lg,rg
def lezo(L,w):  # клинок: дві грані
    b,B=lg([(0,'#f2f4f8'),(.5,'#b1b8c6'),(.51,'#737a8c'),(1,'#4a5063')],0,0,1,0); return B,f'<path d="M0 {-L}L{w} {-L+8}V9H{-w}V{-L+8}Z" fill="url(#{b})" stroke="{K}" stroke-width="2.2" stroke-linejoin="round"/>'
B,l=lezo(38,6); save('dvoruchnyi',B+f'<g transform="rotate(42) translate(0 3)" stroke="{K}" stroke-width="2.2" stroke-linejoin="round">{l}<path d="M0 -32V6" stroke="#5a6174" stroke-width="1.6"/><path d="M-13 8L-10 13.500H10L13 8L10 9H-10Z" fill="#b98a3c"/><rect x="-2.800" y="13.500" width="5.600" height="15" fill="#6b4529"/><circle cx="0" cy="31" r="3.800" fill="#b98a3c"/></g>')
B,l=lezo(19,4.2); save('kyndzhal',B+f'<g transform="rotate(42) translate(0 -2) scale(1.12)" stroke="{K}" stroke-width="2.2" stroke-linejoin="round">{l}<path d="M-8 9H8V13H-8Z" fill="#8d94a6"/><rect x="-2.600" y="13" width="5.200" height="9" fill="#4b2f1c"/><circle cx="0" cy="24.500" r="3" fill="#8d94a6"/></g>')
from smooth import shaft,ST
s_,Sd=ST(); save('spys',Sd+shaft('M-23 24L12 -13',4.4)+f'<g transform="translate(14 -15) rotate(43)"><path d="M0 -17C6 -8 6 0 3 7H-3C-6 0 -6 -8 0 -17Z" fill="url(#{s_})" stroke="{K}" stroke-width="2.2" stroke-linejoin="round"/><path d="M0 -13V5" stroke="#fff" stroke-width="1.4" opacity=".8"/><rect x="-3.4" y="6" width="6.800" height="4" fill="#b98a3c" stroke="{K}" stroke-width="1.8"/></g>')
s_,Sd=lg([(0,'#c3c9d5'),(.5,'#7c8496'),(1,'#3b4151')],.1,0,.9,1); save('molot',Sd+shaft('M-20 26L6 -8',5.6)+f'<g transform="translate(9 -12) rotate(38)"><path d="M-19 -10H19L21 -7V7L19 10H-19L-21 7V-7Z" fill="url(#{s_})" stroke="{K}" stroke-width="2.4" stroke-linejoin="round"/><path d="M-13 -10V10M13 -10V10" stroke="#2f3442" stroke-width="1.8"/><path d="M-17 -6.500H17" stroke="#fff" stroke-width="1.8" opacity=".6"/></g>')
w_,Wd=lg([(0,'#c39a6c'),(.5,'#8a5f3a'),(1,'#4b2f1c')],0,0,1,.2); save('luk',Wd+f'<path d="M-10 -28L-2 22" stroke="{K}" stroke-width="3"/><path d="M-10 -28L-2 22" stroke="#e8e0cf" stroke-width="1.4"/><path d="M-11 -29C14 -26 24 4 -2 24" fill="none" stroke="{K}" stroke-width="8.400" stroke-linecap="round"/><path d="M-11 -29C14 -26 24 4 -2 24" fill="none" stroke="#9a6b42" stroke-width="5" stroke-linecap="round"/><path d="M-8 -28.500C13 -24 20 0 1 20" fill="none" stroke="#d8ae7c" stroke-width="1.500" stroke-linecap="round"/>'+f'<path d="M-24 3L22 -7" stroke="{K}" stroke-width="4.200"/><path d="M-24 3L22 -7" stroke="#c39a6c" stroke-width="2"/><path d="M29 -9L19 -11L21 -2Z" fill="#c3c9d5" stroke="{K}" stroke-width="1.800" stroke-linejoin="round"/><path d="M-25 -1L-19 2L-24 7L-29 8L-27 3Z" fill="#efe6d2" stroke="{K}" stroke-width="1.600" stroke-linejoin="round"/>')
save('mitka',f'<path d="M0 13C-9 2 -13 -4 -13 -12A13 13 0 0 1 13 -12C13 -4 9 2 0 13Z" fill="#14121b" stroke="{BONE}" stroke-width="1.8"/><rect x="-5" y="-17" width="3.4" height="8" rx="1.2" fill="#fff"/><rect x="1.6" y="-17" width="3.4" height="8" rx="1.2" fill="#fff"/>',28)
save('tsil','<path d="M-8 -8L8 8M8 -8L-8 8" stroke="#a02c26" stroke-width="4.6" stroke-linecap="round"/>',14)
save('nazad',L('M4.500 -9L-4.500 0L4.500 9',3.6),14)
# ---- мапа справжнього світу: 500 × 304, 1 пункт = 1/0,735 пікселя гри, лівий верхній кут (160, 100)
import random,math
r=random.Random(5); I='#4a3524'; mx=lambda x:(x-160)*.735; my=lambda y:(y-100)*.735
Pt=[(500*i/50,r.uniform(0,5)) for i in range(50)]+[(500-r.uniform(0,5),304*i/30) for i in range(30)]+[(500-500*i/50,304-r.uniform(0,5)) for i in range(50)]+[(r.uniform(0,5),304-304*i/30) for i in range(30)]
g,Gd=rg([(0,'#dcc798'),(.65,'#c6ab76'),(1,'#8a6c42')],.5,.5,.72); o=Gd+f'<path d="{X.blob(Pt)}" fill="url(#{g})"/>'
for _ in range(46):  # плями старого паперу
    x,y,q=r.uniform(20,480),r.uniform(14,290),r.uniform(6,26); o+=f'<ellipse cx="{x:.0f}" cy="{y:.0f}" rx="{q*1.5:.0f}" ry="{q*.7:.0f}" fill="{r.choice(("#8a6c42","#ecd9ab"))}" opacity="{r.uniform(.05,.13):.2f}"/>'
o+=f'<path d="{X.blob([(mx(x),my(y)) for x,y in((505,232),(640,228),(650,300),(600,318),(500,312))])}" fill="#a8743c" opacity=".34"/><path d="{X.blob([(mx(x),my(y)) for x,y in((606,138),(734,136),(744,200),(700,240),(616,236))])}" fill="#6e6a80" opacity=".42"/><path d="{X.blob([(mx(x),my(y)) for x,y in((350,396),(480,384),(500,452),(420,488),(340,460))])}" fill="#7d8656" opacity=".38"/>'
cy=lambda x:306+13*math.sin((x-280)/62+.6)+4*math.sin((x-280)/21)
o+='<path d="M'+'L'.join(f'{mx(x):.1f} {my(cy(x)):.1f}' for x in range(226,776,10))+f'" fill="none" stroke="#a5834f" stroke-width="13" stroke-linecap="round" opacity=".55"/><path d="M'+'L'.join(f'{mx(x):.1f} {my(cy(x)):.1f}' for x in range(226,776,10))+f'" fill="none" stroke="{I}" stroke-width="2" stroke-dasharray="2 7" stroke-linecap="round" opacity=".8"/>'
def derevo(x,y,k,a=1): return f'<g transform="translate({x:.1f} {y:.1f}) scale({k:.2f})" fill="none" stroke="{I}" stroke-linecap="round" opacity="{a}"><path d="M0 0C-1 -8 1 -12 0 -18" stroke-width="3.2"/><path d="M0 -12L-7 -20M0 -15L7 -23M-4 -17L-9 -17M4 -20L4 -27M0 -18L-2 -26" stroke-width="1.7"/></g>'
T=[]
for y in range(96,540,21):
    for x in range(158,850,24):
        X_,Y_=x+r.uniform(-7,7),y+r.uniform(-5,5)
        if max(250-X_-8,X_-752-8,116-Y_+4,Y_-500-10)>0: T.append((my(Y_),mx(X_),.62))
for l_ in open(f'{R}/assets/world/map.txt'):
    q=l_.split()
    if q[:1]==['obj'] and q[1].startswith('tree') and 250<=int(q[2])<=752 and 120<=int(q[3])<=500: T.append((my(int(q[3])),mx(int(q[2])),.85))
for y,x,k in sorted(T):
    if 8<x<492 and 20<y<299: o+=derevo(x,y,k)
for l_ in open(f'{R}/assets/world/map.txt'):
    q=l_.split()
    if q[:1]!=['obj']: 
        if q[:2]==['flat','bed']: o+=f'<rect x="{mx(int(q[2])):.1f}" y="{my(int(q[3])):.1f}" width="65" height="9" rx="3" fill="#7a5233" stroke="{I}" stroke-width="1.4"/>'
        if q[:1]==['plot'] and int(q[3])>=4: o+=f'<circle cx="{mx(int(q[1])):.1f}" cy="{my(int(q[2])-3):.1f}" r="{3.6 if q[3]=="5" else 2.6}" fill="#d3702a" stroke="{I}" stroke-width="1.2"/>'
        continue
    x,y=mx(int(q[2])),my(int(q[3]))
    if q[1] in('grave','cross'): o+=f'<path d="M{x-4.5:.1f} {y:.1f}v-7c0 -6 9 -6 9 0v7z" fill="#b7ae9c" stroke="{I}" stroke-width="1.4"/>' if q[1]=='grave' else f'<path d="M{x:.1f} {y:.1f}v-12M{x-4:.1f} {y-8:.1f}h8" stroke="{I}" stroke-width="2.2"/>'
    if q[1]=='lamp': o+=f'<path d="M{x:.1f} {y:.1f}v-17h7" fill="none" stroke="{I}" stroke-width="2.2"/><circle cx="{x+7:.1f}" cy="{y-13:.1f}" r="3.4" fill="#f2b04a" stroke="{I}" stroke-width="1.3"/>'
    if q[1]=='mushroom': o+=f'<path d="M{x-4:.1f} {y-3:.1f}c0 -6 8 -6 8 0z" fill="#a0343a" stroke="{I}" stroke-width="1.2"/>'
    if q[1]=='fence': o+=''.join(f'<path d="M{x-40+j*13:.1f} {y:.1f}v-8" stroke="{I}" stroke-width="1.8"/>' for j in range(7))+f'<path d="M{x-41:.1f} {y-5:.1f}h80" stroke="{I}" stroke-width="1.6"/>'
vids=lambda z:re.sub(r'<(linear|radial)Gradient[^>]*>',lambda m:re.sub(r' (x1|y1|x2|y2|cx|cy|r)="([-\d.]+)"',lambda q:f' {q[1]}="{float(q[2])*100:g}%"',m[0]),z); o=vids(o)
open(f'{R}/assets/pictures/mapa.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="500" height="304" viewBox="0 0 500 304">{o}</svg>\n')
c=X.crow(); c=re.sub(r'<(linear|radial)Gradient[^>]*>',lambda m:re.sub(r' (x1|y1|x2|y2|cx|cy|r)="([-\d.]+)"',lambda q:f' {q[1]}="{float(q[2])*100:g}%"',m[0]),c)
open(f'{R}/assets/pictures/voron.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="144" height="124" viewBox="-76 -54 144 124">{c}</svg>\n')
P=f'{UI}/f/node_modules/@fontsource/alegreya-sans'
for w in(500,700):
    for s in('latin','cyrillic'):
        f=TTFont(f'{P}/files/alegreya-sans-{s}-{w}-normal.woff2'); f.flavor=None
        g=f['GSUB'].table if 'GSUB' in f else None; mp={}
        if g:
            for fr in g.FeatureList.FeatureRecord:
                if fr.FeatureTag=='lnum':
                    for li in fr.Feature.LookupListIndex:
                        for st in g.LookupList.Lookup[li].SubTable: st=getattr(st,'ExtSubTable',st); mp.update(getattr(st,'mapping',{}))
        c=0
        for t in f['cmap'].tables:
            for cp,gn in list(t.cmap.items()):
                if 48<=cp<=57 and gn in mp: t.cmap[cp]=mp[gn]; c+=1
        f.save(f'{R}/assets/fonts/ui-{s}-{w}.ttf'); print(s,w,'рівних цифр',c,os.path.getsize(f'{R}/assets/fonts/ui-{s}-{w}.ttf')//1024,'КБ')
import shutil; shutil.copy(f'{P}/LICENSE',f'{R}/assets/fonts/OFL.txt')
