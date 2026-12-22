"""Sonidos de sala de pesas por modelado: golpes -> cuerpos que resuenan -> sala."""
import numpy as np, wave
from scipy.signal import fftconvolve, butter, sosfilt
R=32000; rng=np.random.default_rng(11)
def filt(x,lo=None,hi=None,o=2):
    if lo: x=sosfilt(butter(o,lo,'hp',fs=R,output='sos'),x)
    if hi: x=sosfilt(butter(o,hi,'lp',fs=R,output='sos'),x)
    return x
def cuerpo(f0,n,t60,brillo,dur=1.2,razones=None,semilla=0):
    """Respuesta de un cuerpo metalico: modos inarmonicos, por parejas casi iguales (batido), agudos que mueren antes."""
    g=np.random.default_rng(semilla); k=np.arange(int(R*dur))/R; o=np.zeros(len(k))
    base=razones or [1,1.73,2.33,3.91,4.11,6.30,6.71,8.2,9.3,10.1]
    fs=[f0*b for b in base]+list(f0*g.uniform(1.4,16,n))
    for f in fs:
        if f>R*.46: continue
        T=t60*(f0/f)**.55*g.uniform(.6,1.3); a=(f0/f)**(1.15-brillo)*g.uniform(.35,1)
        for d in(1,1+g.uniform(.002,.009)): o+=a*np.sin(2*np.pi*f*d*k+g.uniform(0,6.28))*np.exp(-6.9*k/T)
    return o/abs(o).max()
def golpes(tiempos,fuerzas,ms,dur=.5):
    """Excitacion: cada contacto es un empujon corto con algo de ruido. Mas ms = mas blando."""
    e=np.zeros(int(R*dur))
    for t,v in zip(tiempos,fuerzas):
        n=max(3,int(R*ms/1000)); p=np.sin(np.pi*np.arange(n)/n)**2*(1+.5*rng.normal(size=n)); i=int(t*R); e[i:i+n]+=v*p[:len(e)-i]
    return e
def castaneteo(t0,n,paso,cae):   # rebotes cada vez mas juntos y flojos
    t,v,T,V=t0,1,[],[]
    for _ in range(n): T.append(t); V.append(v*rng.uniform(.7,1.1)); t+=paso*rng.uniform(.7,1.2); paso*=.78; v*=cae
    return T,V
def bombo(f1,f2,dur,caida):
    k=np.arange(int(R*dur))/R; f=f2+(f1-f2)*np.exp(-k*28); return np.sin(2*np.pi*np.cumsum(f)/R)*np.exp(-k*caida)*np.minimum(k*900,1)
def roce(dur,lo,hi,f0,semilla):  # disco deslizando por el manguito: ruido aspero que hace vibrar el metal
    n=int(R*dur); k=np.arange(n)/n; x=rng.normal(size=n); gr=np.interp(np.arange(n),np.arange(0,n+160,160),rng.uniform(.25,1,len(np.arange(0,n+160,160))))
    x=filt(x*gr,lo,hi)*np.sin(np.pi*k**.6)**1.2; y=fftconvolve(x,cuerpo(f0,20,.12,.5,.25,semilla=semilla))[:n+3000]; return .5*np.pad(x,(0,len(y)-n))/abs(x).max()+.6*y/abs(y).max()
def junta(l):
    o=np.zeros(max(int(t*R)+len(x) for t,x,_ in l)); 
    for t,x,v in l:
        i=int(t*R); m=min(len(x)//3,int(.05*R)); x=x.copy(); x[-m:]*=np.cos(np.linspace(0,np.pi/2,m))**2; o[i:i+len(x)]+=v*x/(abs(x).max()+1e-9)
    return o
def sala(x,moja=.22,rt=.55,cola=.5):
    k=np.arange(int(R*rt))/R; ir=filt(rng.normal(size=len(k)),180,4200)*np.exp(-6.9*k/rt); ir[:int(.012*R)]=0; ir/=np.sqrt((ir**2).sum())
    for t,a in((.013,.5),(.021,-.4),(.034,.33),(.047,-.25)): ir[int(t*R)]+=a
    y=fftconvolve(np.pad(x,(0,int(R*cola))),ir)[:len(x)+int(R*cola)]; return np.pad(x,(0,int(R*cola)))+moja*y
def pule(x,pico=.8,dur=None,sat=1.6):
    x=x/abs(x).max(); x=np.tanh(sat*x)/np.tanh(sat); x=filt(x,45); 
    if dur: x=x[:int(dur*R)]
    n=min(len(x)//3,int(.35*R)); x[-n:]*=np.cos(np.linspace(0,np.pi/2,n))**2; return x/abs(x).max()*pico

def hierro():
    S={}
    S['toque']=pule(sala(junta([(0,fftconvolve(golpes([0,.012],[1,.5],.35,.05),cuerpo(1500,24,.07,.4,.2,semilla=3)),1),(0,bombo(420,240,.05,90),.35)]),.1,.3,.12),.45)
    for i,f in enumerate((255,285,330,400,520)):
        T,V=castaneteo(0,4+i//2,.034,.45); pl=fftconvolve(golpes(T,V,.55),cuerpo(f,55,.62,.55,semilla=20+i)); pl2=fftconvolve(golpes([.004]+[t+.006 for t in T[1:]],V,.4),cuerpo(f*1.37,40,.4,.6,semilla=40+i)); barra=fftconvolve(golpes([0,.02],[1,.4],.8),cuerpo(148,6,.9,.35,razones=[1,2.76,5.4,8.93,13.3],semilla=7))
        S[f'disco{i}']=pule(sala(junta([(0,roce(.17,700,5200,f*2.2,60+i),.2),(.16,pl,1),(.16,pl2,.55),(.16,barra,.3),(.16,bombo(150-6*i,70,.2,20),.6)]),.24),.8,.95)
    T,V=castaneteo(0,3,.05,.5); rack=lambda s:fftconvolve(golpes(T,V,.6),cuerpo(210,60,1.1,.6,semilla=s))
    S['bien']=pule(sala(junta([(0,rack(81),.8),(0,bombo(140,60,.25,16),.7),(.17,rack(82),1),(.17,bombo(130,52,.35,12),.9),(.42,campana(),.62)]),.3,.8,.7),.8,1.9)
    T,V=castaneteo(.0,7,.085,.62); S['mal']=pule(sala(junta([(0,bombo(120,42,.5,9),1),(0,fftconvolve(golpes(T,V,2.2),cuerpo(170,30,.2,.2,semilla=91)),.7),(.02,fftconvolve(golpes([t+.03 for t in T],V,.8),cuerpo(430,30,.16,.4,semilla=92)),.3)]),.2),.8,1.0)
    return S
def campana(f=890,n=1):          # campana de ring: golpe seco y parciales de bronce
    c=cuerpo(f,10,1.9,.5,1.7,razones=[.5,1,1.19,1.51,2.0,2.52,2.66,3.01,4.17],semilla=5); return fftconvolve(golpes([0],[1],.35,.02),c)
def placas():
    S={}; c=lambda s,f=720:cuerpo(f,45,.2,.5,.5,semilla=s)
    S['toque']=pule(sala(junta([(0,fftconvolve(golpes([0,.028],[.6,1],.3,.06),cuerpo(2100,18,.05,.5,.15,semilla=8)),1),(.026,bombo(330,190,.05,80),.4)]),.1,.3,.12),.45)
    for i in range(5):
        l=[]; t=0
        for j in range(2+i//2): l+=[(t,fftconvolve(golpes([0,.007],[1,.6],.45,.05),c(150+i*7+j,640+60*i+35*j)),.75+.25*(j==1+i//2)),(t,bombo(210,95,.12,32),.45)]; t+=.075*rng.uniform(.85,1.15)
        S[f'disco{i}']=pule(sala(junta(l),.2,.45),.8,.75)
    l=[(j*.045*(1-.04*j),fftconvolve(golpes([0,.006],[1,.6],.4,.05),c(200+j,560+25*j)),.45+.08*j) for j in range(7)]
    S['bien']=pule(sala(junta(l+[(.30,bombo(150,58,.3,14),.9),(.55,campana(980),.55)]),.28,.8,.7),.8,1.9)
    S['mal']=pule(sala(junta([(0,bombo(130,48,.4,11),1),(0,fftconvolve(golpes([0,.02,.05],[1,.6,.4],1.2,.1),c(230,380)),.8),(.16,fftconvolve(golpes([0],[1],1.2,.1),c(231,360)),.35)]),.2),.8,.9)
    return S
def campanas(n,paso):            # fin del descanso: campana de ring
    o=np.zeros(int(R*(n*paso+1.6)))
    for i in range(n): c=pule(sala(junta([(0,campana(860),1),(0,bombo(150,70,.1,30),.4)]),.25,.7,.4),.8,1.6); o[int(i*paso*R):int(i*paso*R)+len(c)]+=c
    return pule(o,.8,None,1.2)
def triunfo(S):                 # record: tres discos que suben, barra a los soportes y acorde de campanas
    o=np.zeros(int(R*2.7))
    def p(t,x,v): i=int(t*R); o[i:i+len(x)]+=v*x[:len(o)-i]
    for i,k in enumerate(('disco4','disco2','disco0')): p(i*.15,S[k],.6)
    p(.52,S['bien'],.75)
    for i,f in enumerate((523,659,784,1047)): p(.62+i*.07,campana(f)[:int(1.9*R)],.34)
    return pule(sala(o,.2,.9,.1),.85,2.7,1.3)
def pcm(p,x): (np.clip(x,-1,1)*32767).astype('<i2').tofile(p)
def menu(S,p):                  # sonido del menu HOME: dos discos y el pasador (maximo 3 s)
    o=np.zeros(int(R*1.95))
    for t,x in((0,S['disco0']),(.5,S['disco2']),(1.2,S['toque'])): i=int(t*R); o[i:i+len(x)]+=x[:len(o)-i]
    o=o/abs(o).max()*.7; w=wave.open(p,'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(R)
    w.writeframes((np.repeat(o[:,None],2,1)*32767).astype('<i2').tobytes()); w.close()
if __name__=='__main__':        # uso: python3 herramientas/sonidos.py   (desde la raiz del repo)
    import os
    for nombre,S in(('hierro',hierro()),('placas',placas())):
        os.makedirs('romfs/'+nombre,exist_ok=True)
        for k,x in S.items(): pcm(f'romfs/{nombre}/{k}.pcm',x)
        if nombre=='hierro':
            menu(S,'marca/sonido.wav')
            pcm('romfs/fin.pcm',campanas(3,.42)); pcm('romfs/record.pcm',triunfo(S))
