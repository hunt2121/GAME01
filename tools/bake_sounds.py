"""Усі звуки гри створює цей скрипт: чужих записів немає. assets/sounds/*.wav, моно, 16 біт."""
import numpy as np,os,wave
from scipy.signal import butter,sosfilt,sosfiltfilt
R=22050; OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','assets','sounds'); rg=np.random.RandomState(7)
T=lambda s:np.arange(int(s*R))/R
def flt(x,lo=None,hi=None,o=2,loop=False):
    if lo and hi: s=butter(o,[lo,hi],'band',fs=R,output='sos')
    elif lo: s=butter(o,lo,'high',fs=R,output='sos')
    else: s=butter(o,hi,'low',fs=R,output='sos')
    if loop: n=len(x); return sosfilt(s,np.tile(x,2))[n:]
    return sosfilt(s,x)
def env(n,a,d,p=1.): t=np.arange(n)/R; return np.minimum(1,t/max(a,1e-4))*np.exp(-np.maximum(0,t-a)/d)**p
def noise(s): return rg.randn(int(s*R))
def save(n,x,peak=.8):
    x=np.asarray(x,float); x=x-x.mean(); m=min(len(x)//2,int(.004*R))
    if not n.startswith(('fon_','muzyka')): x[:m]*=np.linspace(0,1,m); x[-m:]*=np.linspace(1,0,m)
    x=x/np.abs(x).max()*peak
    with wave.open(f'{OUT}/{n}.wav','wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x*32767).astype('<i2').tobytes())
    print(f'{n:14}{len(x)/R:6.2f} с  пік {np.abs(x).max():.2f}  середнє {np.sqrt((x**2).mean()):.3f}')
def sweep(s,f0,f1): t=T(s); return np.sin(2*np.pi*np.cumsum(f0*(f1/f0)**(t/s))/R)
for i,(lo,hi) in enumerate(((300,1500),(240,1250),(360,1750))):  # кроки по траві: м'який хрускіт і глухий дотик
    x=flt(noise(.11),lo,hi)*env(int(.11*R),.006,.022); x+=.8*sweep(.11,95,55)*env(int(.11*R),.004,.02); save(f'krok{i+1}',x,.45)
def zamah(n,s,lo,hi,p): x=noise(s); t=T(s)/s; e=np.sin(np.pi*t**.6)**2; k=np.linspace(0,1,len(x)); save(n,(flt(x,lo,lo*2.6)*(1-k)+flt(x,hi,hi*2.2)*k)*e,p)
zamah('zamah',.2,500,1700,.55); zamah('zamah_vazh',.32,240,800,.7)
x=flt(noise(.18),200,2600)*env(int(.18*R),.002,.028)+1.3*sweep(.18,190,60)*env(int(.18*R),.002,.045); save('vluchannia',x,.8)
x=flt(noise(.16),250,1600)*env(int(.16*R),.001,.018)+.9*sweep(.16,300,170)*env(int(.16*R),.001,.035); save('derevo',x,.75)
t=T(.3); x=sum(a*np.sin(2*np.pi*f*t)*np.exp(-t/d) for f,a,d in((1870,.5,.05),(2960,.35,.035),(4210,.2,.02)))+flt(noise(.3),1200,5000)*env(len(t),.001,.012); save('kamin',x,.6)
x=sweep(.55,520,130)*env(int(.55*R),.02,.16)*(1+.4*np.sin(2*np.pi*17*T(.55)))+.5*flt(noise(.55),400,1800)*env(int(.55*R),.05,.13); save('smert',x,.6)
x=sweep(.26,240,95)*env(int(.26*R),.003,.07)+.6*flt(noise(.26),150,900)*env(int(.26*R),.003,.05); save('bil',np.tanh(2*x),.7)
x=flt(noise(.24),350,1400)*np.sin(np.pi*T(.24)/.24)**1.5; save('ryvok',x,.5)
x=flt(noise(.7),900,4200)*env(int(.7*R),.05,.22); t=T(.7)
for _ in range(22): i=rg.randint(0,int(.5*R)); f=rg.uniform(700,1900); n=int(.05*R); x[i:i+n]+=.5*np.sin(2*np.pi*f*(1+T(.05)*6)*T(.05))*env(n,.002,.012)
save('polyv',x,.5)
x=flt(noise(.28),180,1500)*env(int(.28*R),.004,.05); x[int(.09*R):]+=.6*flt(noise(.28),500,2600)[int(.09*R):]*env(len(x)-int(.09*R),.01,.05); save('zemlia',x,.65)
x=np.zeros(int(.3*R)); 
for i in range(9): j=int(i*.022*R); n=int(.03*R); x[j:j+n]+=flt(noise(.03),1200,3600)*env(n,.001,.006)*rg.uniform(.5,1)
save('nasinnia',x,.45)
def dzvin(fs,s,step,d): 
    x=np.zeros(int(s*R))
    for i,f in enumerate(fs): j=int(i*step*R); t=np.arange(len(x)-j)/R; x[j:]+=np.exp(-t/d)*(np.sin(2*np.pi*f*t)+.35*np.sin(2*np.pi*2.01*f*t)*np.exp(-t/d*1.5)+.12*np.sin(2*np.pi*3.98*f*t)*np.exp(-t/d*3))
    return x
save('zbir',dzvin((392,587),.4,.07,.09)+.5*np.pad(flt(noise(.08),300,1500)*env(int(.08*R),.002,.02),(0,int(.4*R)-int(.08*R))),.5)
save('moneta',dzvin((1318,1975),.45,.06,.11),.4); save('natysk',dzvin((660,),.09,0,.018),.3); save('nema',dzvin((233,196),.26,.09,.05),.35)
x=np.zeros(int(.5*R))
for j in(.0,.17,.33): i=int(j*R); n=int(.12*R); x[i:i+n]+=flt(noise(.12),500,2400)*env(n,.004,.026)
save('yizha',x,.5)
x=np.zeros(int(.75*R))
for j,f in((0,300),(.17,350),(.34,410)): i=int(j*R); n=int(.15*R); x[i:i+n]+=sweep(.15,f,f*1.7)*env(n,.012,.04)
save('zillia',x,.5)
x=sweep(.3,620,190)*env(int(.3*R),.001,.05)+.8*flt(noise(.3),900,3200)*env(int(.3*R),.02,.06); save('luk',x,.55)
def kar(s,f): t=T(s); q=f*(1+.12*np.sin(np.pi*t/s)); ph=2*np.pi*np.cumsum(q)/R; z=np.sign(np.sin(ph))*.5+.5*np.sin(ph*.5); z=z*(1+.5*rg.randn(len(t))); return flt(z,650,2300)*np.sin(np.pi*np.clip(t/s,0,1))**.5
x=np.concatenate([kar(.27,330),np.zeros(int(.12*R)),kar(.33,300)]); save('voron',x,.55)
# фон: кінець плавно переходить у початок
def kolo(f,s): 
    k=rg.randn(int(s*R)); S=np.fft.rfft(k); fr=np.fft.rfftfreq(len(k),1/R); return np.fft.irfft(S*f(fr),len(k))
L=16; t=T(L); viter=lambda c:kolo(lambda f:np.where(f>20,1,0)/(1+(f/c)**2),L)
gust=1+.45*np.sin(2*np.pi*2*t/L)+.25*np.sin(2*np.pi*5*t/L+1); v=viter(260)*gust
x=v/np.abs(v).max()
for _ in range(9):  # поодинокі пташки
    i=rg.randint(0,int((L-1)*R)); f=rg.uniform(2100,3400)
    for q in range(rg.randint(2,5)): n=int(.07*R); j=i+int(q*.11*R); x[j:j+n]+=rg.uniform(.05,.12)*np.sin(2*np.pi*f*(1+.18*np.sin(np.pi*T(.07)/.07))*T(.07))*np.hanning(n)
save('fon_den',x,.5)
v=viter(180)*gust; x=.9*v/np.abs(v).max()
for f,a,per,ph in((4100,.07,.64,0),(3780,.05,.8,.3),(4420,.035,1.0,.55)):  # цвіркуни
    g=((t/per+ph)%1)<.42; x+=a*np.sin(2*np.pi*f*t)*(.5+.5*np.sin(2*np.pi*32*t))*flt(g.astype(float),hi=40)
save('fon_nich',x,.5)
# музика: повільна скринька над тихим гулом, ля мінор, 48 секунд, замкнена в коло
BPM=60; bar=4*60/BPM; N=12; L=bar*N; x=np.zeros(int(L*R)); f=lambda m:440*2**((m-69)/12)
CH=[(45,57,60,64),(41,53,57,60),(48,55,60,64),(43,55,59,62),(45,57,60,64),(50,57,62,65),(41,53,57,60),(40,52,56,59),(45,57,60,64),(41,53,57,60),(50,57,62,65),(40,52,56,59)]
MEL=[(76,0),(72,1.5),(71,2.5),(69,0),(72,2),(67,0),(76,1.5),(74,3),(71,0),(67,2),(69,0),(72,1),(76,2),(77,0),(74,2),(72,0),(69,1.5),(71,0),(68,2),(69,0),(76,2),(72,0),(77,1),(76,2.5),(74,0),(69,2),(68,0),(71,2)]
SP=[3,2,3,2,3,2,2,2,2,3,2,2]
def add(i,y): i=int(i); idx=(i+np.arange(len(y)))%len(x); np.add.at(x,idx,y)
for b,c in enumerate(CH):
    t=T(bar*1.35); e=np.sin(np.pi*np.clip(t/(bar*1.35),0,1))**1.2
    for k,m in enumerate(c): add(b*bar*R,(.16 if k==0 else .075)*e*(np.sin(2*np.pi*f(m)*t+.6*np.sin(2*np.pi*.23*t))+.5*np.sin(2*np.pi*f(m)*1.003*t)+.15*np.sin(4*np.pi*f(m)*t)))
i=0
for b,n in enumerate(SP):
    for m,q in MEL[i:i+n]:
        t=T(3.2); y=.17*np.exp(-t/.75)*(np.sin(2*np.pi*f(m)*t)+.4*np.sin(2*np.pi*3.01*f(m)*t)*np.exp(-t/.12)+.2*np.sin(2*np.pi*2*f(m)*t)*np.exp(-t/.4)); y[:40]*=np.linspace(0,1,40)
        for d,a in((0,1),(.38,.32),(.76,.13)): add((b*bar+q)*R+d*R,a*y)
    i+=n
save('muzyka',flt(x,hi=5200,loop=True),.6)
