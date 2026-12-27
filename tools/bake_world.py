"""Пече ресурси світу й героя: assets/world/*. Потрібні вихідні файли з архіву interfeis.zip (prem.py, rpg.py...) і heroi.zip."""
import sys,os,math,random
UI=os.environ.get('GAME_ART','/home/claude/ui'); K_=os.environ.get('GAME_HERO','/tmp/hz'); OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','assets','world')
sys.path.insert(0,UI); os.chdir(UI)
from prem import *
import numpy as np
from PIL import Image,ImageDraw
W,H=1000,620; OX,OY=280,170; IN=(250,116,752,500)   # межі, де можна ходити
GAIN=np.array([1.,1.,1.]); rn=random.Random(11)   # світло підсилює сама гра
def gain(im):
    a=np.array(im.convert('RGBA')).astype(float); a[...,:3]=np.clip(a[...,:3]*GAIN,0,255); a[a[...,3]==0]=0; return Image.fromarray(a.astype('uint8'),'RGBA')
# ---------- земля
def noise(s,seed):
    r=np.random.RandomState(seed); g=r.rand(H//s+3,W//s+3); y=np.arange(H)/s; x=np.arange(W)/s; yi,xi=y.astype(int),x.astype(int); fy=(y-yi)[:,None]; fx=(x-xi)[None]; fy=fy*fy*(3-2*fy); fx=fx*fx*(3-2*fx)
    a=g[yi][:,xi]; b=g[yi][:,xi+1]; c=g[yi+1][:,xi]; d=g[yi+1][:,xi+1]; return (a*(1-fx)+b*fx)*(1-fy)+(c*(1-fx)+d*fx)*fy
n=noise(46,1)*.65+noise(17,2)*.35; pal=np.array([[62,78,62],[72,89,66],[84,100,70]]); a=pal[(n>.46).astype(int)+(n>.6).astype(int)].astype(float)
X=np.arange(W); cy=OY+136+13*np.sin((X-OX)/62+.6)+4*np.sin((X-OX)/21); Y=np.arange(H)[:,None]; YY,XX=np.mgrid[:H,:W]
wid=13*np.clip(np.minimum(X-(IN[0]-40),IN[2]+40-X)/46.,-1.2,1); dd=np.abs(Y-cy[None])-(wid[None]+noise(9,5)*7*(wid[None]>0))
a[dd<0]=[122,104,80]; a[(dd>=-2)&(dd<0)]=[100,86,68]; a[(dd<-4)&(noise(6,8)>.66)]=[134,116,90]
# до лісу земля темнішає
edge=np.maximum.reduce([IN[0]-XX,XX-IN[2],IN[1]-YY,YY-IN[3]]); dk=np.clip((edge+18+14*(noise(14,9)-.5))/60.,0,1); a*=(1-.5*np.clip(dk,0,1))[...,None]
im=Image.fromarray(np.dstack([a.astype('uint8'),np.full((H,W),255,'uint8')]),'RGBA').copy(); p=im.load(); d=ImageDraw.Draw(im)
onpath=lambda x,y:abs(y-cy[min(W-1,max(0,int(x)))])<=21 and IN[0]-45<x<IN[2]+45
for _ in range(44):
    x=rn.randrange(IN[0],IN[2]); y=int(cy[x]+rn.randrange(-8,9)); w=rn.choice((3,4,5)); d.rectangle((x,y,x+w,y+1),fill=h('8f8676')); d.line((x,y,x+w-1,y),fill=h('a89f8c')); d.line((x,y+2,x+w,y+2),fill=h('54493c'))
for _ in range(3200):
    x,y=rn.randrange(4,W-5),rn.randrange(5,H-4)
    if onpath(x,y): continue
    t=n[y,x]; hi=h('93ad72') if t>.6 else h('7f9a66') if t>.46 else h('6c8662'); lo=h('4a604c')
    if edge[y,x]>14: hi,lo=h('4c6048'),h('33443a')
    k=rn.choice((0,0,1,2))
    if k==0: p[x,y]=hi; p[x,y+1]=lo
    elif k==1:
        for dx,dy in((0,0),(0,-1),(-1,0),(2,0),(2,-1),(1,1)): p[x+dx,y+dy]=hi if dy<0 or dx in(-1,2) else lo
    else:
        for dx,dy in((0,-2),(0,-1),(-2,-1),(-1,0),(2,-1),(1,0)): p[x+dx,y+dy]=hi
        p[x,y]=lo
for _ in range(90):
    x,y=rn.randrange(IN[0],IN[2]),rn.randrange(IN[1],IN[3])
    if not onpath(x,y): p[x,y]=h(rn.choice(('d8cfe8','e8d9a0','c98fa0'))); p[x,y+1]=h('4a604c')
# ---------- дерева
leaf=[h('7a2f2a'),h('a9482c'),h('d0713a'),h('e8a052')]
def tree(seed,S=1.0,leaves=.42):
    r=random.Random(seed); t=new(150,130); e=ImageDraw.Draw(t); cols=[h('2a2026'),h('45343a'),h('63494a'),h('876659')]; segs=[]; bx=75
    def br(x0,y0,a_,L,w):
        x1,y1=x0+L*math.cos(a_),y0+L*math.sin(a_); segs.append((x0,y0,x1,y1,w))
        if L>6.5:
            for k in(-1,1): br(x1,y1,a_+k*r.uniform(.28,.72)+.05,L*r.uniform(.62,.8),w*.66)
    br(bx,122,-math.pi/2+r.uniform(-.12,.12),27*S,8*S)
    for x0,y0,x1,y1,w in segs: e.line((x0,y0,x1,y1),fill=cols[1],width=max(1,round(w)))
    e.polygon([(bx-5,122),(bx+5,122),(bx+10,127),(bx-10,127)],fill=cols[1]); pp=t.load(); A_=np.array(t)[...,3]>0
    for y_ in range(1,129):
        for x_ in range(2,149):
            if A_[y_,x_]:
                if not A_[y_,x_-1]: pp[x_,y_]=cols[3] if y_<118 else cols[2]
                elif not A_[y_,x_-2]: pp[x_,y_]=cols[2]
                elif not A_[y_,x_+1]: pp[x_,y_]=cols[0]
    for x0,y0,x1,y1,w in segs:
        if w<2.6 and r.random()<leaves:
            for _ in range(r.randrange(2,5)):
                lx,ly=int(x1+r.uniform(-4,4)),int(y1+r.uniform(-3,3)); c=r.randrange(4)
                for dx,dy in((0,0),(1,0),(0,1)):
                    if 1<=lx+dx<149 and 1<=ly+dy<129: pp[lx+dx,ly+dy]=leaf[max(0,c-dy)]
    return outline(t,h('17121a'))
SPR={}   # назва -> (зображення, точка ніг)
def reg(name,s,foot=None):
    b=s.getbbox(); f=foot or (s.width//2,s.height-1); SPR[name]=(s.crop(b),(f[0]-b[0],f[1]-b[1]))
for i,(sd,S) in enumerate(((3,1.0),(9,.95),(21,.9),(14,.86),(5,1.05),(33,.92))): reg(f'tree{i}',tree(sd,S),(75,126))
for m in('stone','mushroom','herb'): reg(m,out(Ih[m]))
GR=['..sSSs..','.sSSSSs.','sSSSSSSs','sSsDDSSs','sSSSSSsD','sSsDSSsD','sSSSSSsD','sSSSSssD','sSSSSssD','ssssssDD']; CR=['...SS...','...SS...','.SSSSSs.','.SSSSSs.','...Ss...','...Ss...','...Ss...','...Ss...','..DDDD..']
reg('grave',out(GR)); reg('cross',out(CR))
fe=new(130,16)
for k in range(10):
    x=1+k*12
    if k<9:
        for yy,c in((3,'a0785a'),(4,'6d4a38'),(5,'17121a'),(8,'8a6248'),(9,'5d3e30'),(10,'17121a')): ImageDraw.Draw(fe).line((x+3,yy,x+12,yy),fill=h(c))
    fe.alpha_composite(out(['bb','bB','bB','bB','bB','bB','bB','bB','BB']),(x,0))
reg('fence',fe,(56,11))
bed=new(88,14); q=bed.load()
for j in range(14):
    for i in range(88):
        e=min(i,87-i)+min(j,13-j)
        if e>=3: q[i,j]=h('2a1b1c') if e==3 or j==13 else h('6e4a38') if j<3 else h('4e3029') if (i*5+j*7)%13 else h('6a4437')
reg('bed',bed,(0,0)); wet=new(15,9); q=wet.load()
for j in range(9):
    for i in range(15):
        if ((i-7)/7.4)**2+((j-4)/4.4)**2<=1: q[i,j]=h('2f1f22') if (i*3+j*5)%7 else h('3d4a5c')
reg('wet',wet,(7,6)); reg('pumpkin',pumpkin(1)); reg('pumpkin_s',pumpkin(0)); reg('sprout0',sprout(0)); reg('sprout1',sprout(1))
wd=new(15,9); q=wd.load()
for dx,dy in((3,5),(3,4),(2,3),(5,5),(5,4),(6,3),(8,6),(8,5),(9,4),(7,4),(11,5),(11,4),(12,3),(10,3),(3,6),(5,6),(8,7),(11,6)): q[dx,dy]=h('8fa86a') if dy<5 else h('56704c')
reg('weeds',wd,(7,7))
lp=new(18,52)
for j in range(14,51):
    for i,c in enumerate(('876659','63494a','45343a')): lp.putpixel((6+i,j),h(c))
for i in range(6,15): lp.putpixel((i,14),h('876659')); lp.putpixel((i,15),h('45343a'))
outline(lp,h('17121a')); ll=out(Ih['lantern']); lp2=new(26,60); lp2.alpha_composite(lp,(0,8)); lp2.alpha_composite(ll,(9,24)); reg('lamp',lp2)
GHOST=['....dddd....','..ddMMMMdd..','.dMMMMMMMMd.','.dMWWMMWWMd.','dMMWWMMWWMMd','dMMMMMMMMMMd','dMMMMMMMMMMd','dMMdMMMMdMMd','.dd.dMMd.dd.','.....dd.....']; BAT=['d..........d','dd........dd','dMd.dddd.dMd','.dMdMMMMdMd.','..dMRMMRMd..','..dMMMMMMd..','...dMMMMd...','....d..d....']; BAT2=['............','....dddd....','..ddMMMMdd..','.dMdMMMMdMd.','dMdMRMMRMdMd','dd.dMMMMd.dd','d...dMMd...d','....d..d....']
for nm,m in(('ghost',GHOST),('bat0',BAT),('bat1',BAT2)):
    s=out(m); reg(nm,s); w=np.array(s); w[w[...,3]>0]=255; reg(nm+'_w',Image.fromarray(w))
for sr in(3,5,6,7,8,9,15):
    s=new(2*sr+14,2*int(sr*.28+3)+3); c=(s.width//2,s.height//2); q=s.load()
    for y in range(s.height):
        for x in range(s.width):
            if ((x-c[0]-0)/(sr+3))**2+((y-c[1])/(sr*.28+1.4))**2<=1: q[x,y]=(20,24,38,107)
    reg(f'sh{sr}',s,(c[0]-2,c[1]))
vo=Image.open(f'{UI}/a/crow.png').convert('RGBA'); reg('voron',vo,(vo.width//2,vo.height-1))
st=Image.open(f'{K_}/zbroya/strila.png').convert('RGBA')
for dr,im_ in(('r',st),('l',st.transpose(0)),('d',st.transpose(4)),('u',st.transpose(2))): SPR['strila_'+dr]=(im_,(im_.width//2,im_.height//2))
NOGAIN={k for k in SPR if k.startswith('sh')}
# світляні частини, які не темніють уночі
EM={}
for nm in('lamp',):
    s,f=SPR[nm]; w=np.array(s).astype(int); k=(w[...,0]>215)&(w[...,1]>130)&(w[...,3]>0); w[~k]=0; EM[nm+'_e']=(Image.fromarray(w.astype('uint8')),f)
for nm,c in(('ghost','W'),('bat0','R'),('bat1','R')):
    m=dict(ghost=GHOST,bat0=BAT,bat1=BAT2)[nm]; s=new(len(m[0])+2,len(m)+2)
    for j,r_ in enumerate(m):
        for i,ch in enumerate(r_):
            if ch==c: s.putpixel((i+1,j+1),h('f4f0ff') if c=='W' else h('ff6a4a'))
    full=out(m); b=full.getbbox(); EM[nm+'_e']=(s.crop(b) if s.size==full.size else s,SPR[nm][1])
def pack(items,Wp,fn,extra=''):
    x=y=1; rh=0; o=[]; items=sorted(items,key=lambda t:-t[1].height)
    for t in items:
        w,hh=t[1].size
        if x+w+1>Wp: x=1; y+=rh+1; rh=0
        o.append((t,x,y)); x+=w+1; rh=max(rh,hh)
    A_=new(Wp,y+rh+1)
    with open(f'{OUT}/{fn}.txt','w') as f:
        f.write('# назва x y ширина висота ніг_x ніг_y\n'+extra)
        for (nm,s,ft),x,y in sorted(o,key=lambda t:t[0][0]): A_.paste(s,(x,y)); f.write(f'{nm} {x} {y} {s.width} {s.height} {ft[0]} {ft[1]}\n')
    A_.save(f'{OUT}/{fn}.png'); print(fn,A_.size,len(items))
# ---------- карта
M=[]; shad=lambda x,y,r:M.append(f'shadow sh{r} {x} {y}'); r=random.Random(5); T=[]
def put(nm,x,y,sr=0,col=None):
    M.append(f'obj {nm} {x} {y} {sr}'); 
    if col: M.append(f'block {x} {y} {col[0]} {col[1]}')
def ptree(x,y,k):
    T.append((x,y)); put(f'tree{k}',x,y,15,(8,4))
    if edge[min(H-1,y),min(W-1,x)]<30:
        for _ in range(16):
            lx,ly=int(x+r.gauss(0,17)),int(y+r.gauss(4,6))
            if 0<lx<W-2 and 0<ly<H-1: p[lx,ly]=leaf[r.randrange(1,4)]; p[lx+1,ly]=leaf[r.randrange(0,3)]
for x,y,k in((158,62,0),(408,112,1),(18,186,2),(330,48,3)): ptree(x+OX,y+OY,k)
for x,y,k in((300,196,4),(372,176,5),(300,392,1),(388,440,0),(560,430,5),(470,468,3),(612,470,2),(724,452,4),(748,250,0),(268,250,3)): ptree(x,y,k)
for gy_ in range(20,H+60,17):
    for gx_ in range(-10,W+30,27):
        x,y=int(gx_+r.uniform(-9,9)+(gy_//17%2)*13),int(gy_+r.uniform(-5,5)); e=max(IN[0]-x-22,x-IN[2]-22,IN[1]-y,y-IN[3]-26)
        if e<6 or (e<24 and r.random()<.35): continue
        if y<H-1 and 0<=x<W: put(f'tree{r.randrange(6)}',x,y,15,(8,4) if e<34 else None)
        elif y>=H-1: put(f'tree{r.randrange(6)}',x,min(y,H+50),0)
for m,x,y,s,c in(('stone',352,178,5,(7,4)),('stone',120,176,5,(7,4)),('mushroom',36,104,3,None),('mushroom',45,108,3,None),('herb',116,150,3,None),('grave',246,52,5,(5,3)),('cross',306,64,5,(4,3)),('cross',224,64,5,(4,3)),('grave',288,50,5,(5,3))): put(m,x+OX,y+OY,s,c)
for i,(x,y) in enumerate(((628,158),(654,154),(682,160),(710,156),(630,186),(658,190),(686,184),(714,190),(644,216),(674,214),(704,220))): put('grave' if i%3 else 'cross',x+r.randrange(-3,4),y+r.randrange(-2,3),5,(5,3))
for m,x,y in(('mushroom',300,210),('mushroom',292,214),('herb',420,390),('stone',340,350),('mushroom',640,440),('mushroom',652,436),('herb',600,380),('stone',690,372),('herb',330,150),('stone',440,150),('herb',560,480),('mushroom',404,460)): put(m,x,y,3 if m!='stone' else 5,(7,4) if m=='stone' else None)
put('fence',182+56+OX,33+OY,0); M.append(f'block {182+58+OX} {31+OY} 58 3')
put('lamp',198+OX,112+OY,5,(4,3)); put('lamp',690,312,5,(4,3)); put('lamp',352,300,5,(4,3))
for x,y in((198+OX,112+OY),(690,312),(352,300)): M.append(f'light {x+9} {y-24}')
gx,gy=250+OX,78+OY
for k in range(3): M.append(f'flat bed {gx} {gy+k*17}')
for c in range(5):
    for r_ in range(3):
        st=5 if (c,r_) in((0,0),(1,0),(4,0),(2,1),(0,2)) else 4 if (c,r_) in((2,0),(3,1),(3,0)) else 2+(c+r_)%2; M.append(f'plot {gx+9+c*17} {gy+12+r_*17} {st}')
M+= [f'start {232+OX} {126+OY}',f'walk {IN[0]} {IN[1]} {IN[2]} {IN[3]}']
for k,x,y in(('ghost',650,204),('ghost',692,232),('ghost',624,240),('bat',340,220),('bat',330,420),('ghost',420,420)): M.append(f'enemy {k} {x} {y}')
open(f'{OUT}/map.txt','w').write('# карта світу, усі числа в пікселях гри\n'+'\n'.join(M)+'\n')
gain(im).convert('RGB').save(f'{OUT}/ground.png'); print('ground',im.size,'дерев',sum('tree' in m for m in M))
pack([(k,s if k in NOGAIN else gain(s),f) for k,(s,f) in SPR.items()]+[(k,s,f) for k,(s,f) in EM.items()],512,'sprites')
# ---------- світло
# без крапок: рівний перехід. WARM — різниця між світлом ліхтаря й ніччю, поділена на 1,46 / 1,05 / 1
WARM=((1.40-.20)/1.46,(1.00-.26)/1.05,.64-.50)
def light(rad,v,pw,name):
    s=2*rad+1; yy,xx=np.mgrid[:s,:s]; q=np.hypot(xx-rad,(yy-rad)*1.2)/rad; L=v*np.clip(1-q,0,1)**pw; t=np.clip(1-q,0,1); L=v*(t*t*(3-2*t))**pw; o=np.zeros((s,s,4),'uint8'); o[...,0]=np.round(L*WARM[0]*255); o[...,1]=np.round(L*WARM[1]*255); o[...,2]=np.round(L*WARM[2]*255); o[...,3]=255; Image.fromarray(o).save(f'{OUT}/{name}.png')
light(112,1.0,1.0,'light_lamp'); light(60,.42,1.0,'light_hero')
yy,xx=np.mgrid[:197,:426]; v=np.hypot((xx-213)/(426*.62),(yy-98.5)/(197*.78)); vv=np.clip((1.12-.42*np.clip(v,0,1.3)**2)/1.05,.55,1); Image.fromarray(np.dstack([vv*0]*3+[(1-vv)*255]).astype('uint8')).save(f'{OUT}/vignette.png')
# ---------- фони меню й вибору героя (без самого героя: його гра малює живим)
import sceny
sceny.menu().save(f'{OUT}/../pictures/menu.png'); hero_=Image.open(f'{UI}/a/hero.png').convert('RGBA'); Image.new('RGBA',hero_.size,(0,0,0,0)).save('/tmp/porozhno.png')
_op=Image.open; sceny.Image=type('I',(),dict(open=staticmethod(lambda p,*a:_op('/tmp/porozhno.png' if str(p).endswith('hero.png') else p,*a)),fromarray=staticmethod(Image.fromarray),new=staticmethod(Image.new)))
sceny.vybir().save(f'{OUT}/../pictures/vybir.png')
# ---------- герой: усі пози в одному аркуші, обрізані
F=[]; SH=(74,80,79)
def frames(path,cw,ch,fx,fy,name,cnt=None):
    s=np.array(Image.open(path).convert('RGBA')); s[(s[...,:3]==SH).all(-1)]=0; tot=s.shape[1]//cw
    for j,dr in enumerate('dlru'):
        for i in range(cnt or tot):
            c=s[j*ch:(j+1)*ch,i*cw:(i+1)*cw]; im_=Image.fromarray(c); b=im_.getbbox()
            if not b: continue
            F.append((f'{name}_{dr}{i}',gain(im_.crop(b)),(fx-b[0],fy-b[1]))); w=c.copy(); k=(c[...,:3]>=250).all(-1)&(c[...,3]>0); w[~k]=0; wi=Image.fromarray(w); b2=wi.getbbox()
            if b2: F.append((f'{name}_{dr}{i}_e',wi.crop(b2),(fx-b2[0],fy-b2[1])))
frames(f'{K_}/heroi/spokii.png',88,88,44,58,'idle'); frames(f'{K_}/heroi/khodba.png',88,88,44,58,'walk'); frames(f'{K_}/heroi/bih.png',88,88,44,58,'run')
for n_ in('mech','dvoruchnyi_mech','kyndzhal','sokyra','kosa','spys','molot'): frames(f'{K_}/udary/{n_}.png',168,160,84,96,n_)
# удар на ходу: зброя окремо (A позаду тіла, B спереду), тіло гра бере з бігу або ходьби
import inspect,zbroia as Zb
src=inspect.getsource(Zb.view).replace("s=q['s']*A['lun']","s=0").replace("def view(","def _shary(")
src=src.replace("ImageDraw.Draw(im).ellipse((x-9,y-2,x+9,y+2),fill=SHA+(255,)); ","").replace("    im.alpha_composite(ba,(x-CX,y-GY))\n","    zad=im.copy(); im.paste((0,0,0,0),(0,0,CW,CH))\n").replace("    return im\n","    return zad,im\n")
exec(src,Zb.__dict__)
for n_,en in(('Меч','mech'),('Дворучний меч','dvoruchnyi_mech'),('Кинджал','kyndzhal'),('Сокира','sokyra'),('Коса','kosa'),('Спис','spys'),('Молот','molot'),('Лук','luk')):
    for dr in 'dlru':
        base='r' if dr=='l' else dr; sim=Zb.Hero(base); sim.run_to(2,'st')
        for i,q_ in enumerate(Zb.plan(n_,base)[:-1]):
            if n_=='Лук': q_=dict(q_,fx=None)   # стрілу гра малює сама, вона летить
            for lay,s in zip('AB',Zb._shary(base,n_,q_,sim.c)):
                if dr=='l': s=Zb.mirror(s)
                b=s.getbbox()
                if not b: continue
                F.append((f'{en}{lay}_{dr}{i}',gain(s.crop(b)),(84-b[0],96-b[1]))); w=np.array(s); w[~((w[...,:3]>=250).all(-1)&(w[...,3]>0))]=0; wi=Image.fromarray(w); b2=wi.getbbox()
                if b2: F.append((f'{en}{lay}_{dr}{i}_e',wi.crop(b2),(84-b2[0],96-b2[1])))
pack(F,1024,'hero')
