"""Musica de fondo original, sintetizada desde cero. Dos bucles: menu (tranquilo) y entreno (phonk).
Uso: python3 herramientas/musica.py   (desde la raiz del repo, despues de sonidos.py)"""
import numpy as np, os, sys
from scipy.signal import butter, sosfilt, fftconvolve, resample_poly
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import sonidos as K
R=32000; SAL=22050; rng=np.random.default_rng(5)
hz=lambda m:440*2**((m-69)/12)
def lp(x,f,o=2): return sosfilt(butter(o,f,'lp',fs=R,output='sos'),x)
def hp(x,f,o=2): return sosfilt(butter(o,f,'hp',fs=R,output='sos'),x)
def env(n,a,d): k=np.arange(n)/R; return np.minimum(k/a,1)*np.exp(-k/d)
class Pista:                    # suma en circulo: lo que se sale por el final entra por el principio, y el bucle no se nota
    def __init__(s,dur): s.n=int(round(dur*R)); s.x=np.zeros(s.n)
    def pon(s,t,y,v=1):
        i=int(round(t*R))
        for a in range(0,len(y),s.n): np.add.at(s.x,(i+a+np.arange(len(y[a:a+s.n])))%s.n,v*y[a:a+s.n])
def bombo(f=48,p=130,d=.32,dur=.5):
    k=np.arange(int(dur*R))/R; fr=f+p*np.exp(-k*32); y=np.sin(2*np.pi*np.cumsum(fr)/R)*np.exp(-k/d); y[:90]+=hp(rng.normal(size=90),1500)*.25; y*=np.minimum(1,(dur-k)*60); return np.tanh(1.9*y)
def caja(tono=190,d=.13):
    n=int(.35*R); k=np.arange(n)/R; r=hp(rng.normal(size=n),1300)*np.exp(-k/d); r/=abs(r).max(); return .75*r+.55*np.sin(2*np.pi*tono*k*(1+.15*np.exp(-k*60)))*np.exp(-k*26)
def plato(d=.03,dur=.12):
    n=int(dur*R); k=np.arange(n)/R; y=hp(rng.normal(size=n),7500,4)*np.exp(-k/d); return y/abs(y).max()
def sub(m,dur,sucio=1.6,desde=None):
    n=int(dur*R); k=np.arange(n)/R; f=np.full(n,hz(m))
    if desde: f=hz(m)+(hz(desde)-hz(m))*np.exp(-k*14)
    y=np.sin(2*np.pi*np.cumsum(f)/R)*np.minimum(k/.004,1)*np.minimum(1,(dur-k)/.03)*np.exp(-k*.9); return np.tanh(sucio*y)
def rhodes(m,dur,v=1):
    n=int((dur+.5)*R); k=np.arange(n)/R; f=hz(m); mod=np.sin(2*np.pi*f*k)*1.1*v*np.exp(-k*2.6)+.25*np.sin(2*np.pi*14*f*k)*np.exp(-k*22)
    y=np.sin(2*np.pi*f*k*1.0006+mod)+.5*np.sin(2*np.pi*f*.9985*k+.6*mod); return y*np.minimum(k/.006,1)*np.exp(-k/1.5)*np.where(k<dur,1,np.exp(-(k-dur)*9))*(1+.10*np.sin(2*np.pi*4.6*k))*v
def cencerro(m,dur=.32):       # el sonido del phonk: dos cuadradas desafinadas con golpe seco
    n=int(dur*R); k=np.arange(n)/R; f=hz(m); q=lambda f:np.tanh(4*np.sin(2*np.pi*f*k)); y=q(f)+q(f*1.4983)*.65; y=sosfilt(butter(2,[f*.8,min(f*6,7000)],'bp',fs=R,output='sos'),y); return np.tanh(1.5*y)*(.35*np.exp(-k*9)+.65*np.exp(-k*32))*np.minimum(1,(dur-k)*50)
def eco(x,t,v,n=3):
    y=x.copy()
    for i in range(1,n+1): y+=np.roll(lp(x,3800/i),int(round(t*i*R)))*v**i
    return y
def baja(k,golpes,prof,largo): # el bombo aparta al resto un instante
    g=np.ones(k)
    for t in golpes: i=int(t*R); n=int(largo*R); j=(i+np.arange(n))%k; g[j]=np.minimum(g[j],1-prof*np.exp(-np.arange(n)/(n*.35)))
    return g
def altavoz(x):                # los altavoces de la consola no dan graves: menos subgrave y mas armonicos para que el bajo se entienda
    g=lp(x,140); a=lp(hp(np.tanh(6*g)-1.2*g,170),1400); return x-.55*g+.55*a
def guarda(x,nom,nivel):
    x=hp(np.concatenate([x[-R:],x]),35)[R:]; x=x/np.sqrt((x**2).mean()); x=np.tanh(x*.42)/np.tanh(1.6)*nivel
    y=resample_poly(np.concatenate([x[-R:],x,x[:R]]),441,640); m=int(round(len(x)*441/640)); y=y[SAL:SAL+m]; print(nom,'%.1f s'%(m/SAL),'pico %.2f'%abs(y).max(),'%d KB'%(m*2/1024))
    (np.clip(y,-1,1)*32767).astype('<i2').tofile(nom); return y

def menu(S):                    # 84 ppm, la menor, con swing; la sala de pesas a primera hora
    b=60/84; P=[Pista(16*4*b) for _ in range(4)]; bat,baj,tec,mel=P; bom=[]
    AC=[(45,(60,64,67,71)),(41,(60,64,69,72)),(38,(60,65,69,76)),(40,(59,62,68,74))]
    sw=lambda i:(i//2)*.5*b+(i%2)*.29*b      # corcheas partidas, la segunda tarde
    disco=[S['disco%d'%i][int(.155*R):] for i in range(5)]
    for c in range(16):
        t=c*4*b; r,ac=AC[c%4]
        for g in((0,1.75*b,2.5*b) if c%4!=3 else (0,1.5*b,2.5*b,3.5*b)): bat.pon(t+g,bombo(50,110,.2,.4),.95); bom.append(t+g)
        for g in(b,3*b): bat.pon(t+g,caja(185,.09),.42); bat.pon(t+g,hp(disco[2],300),.20)          # la caja lleva un disco detras
        for i in range(16): bat.pon(t+sw(i),plato(.018 if i%4 else .04),(.10 if i%2 else .17)*rng.uniform(.8,1.1))
        if c%8==7: bat.pon(t+3.5*b,disco[4],.2); bat.pon(t+3.75*b,disco[3],.24)
        for g,m,d in((0,r,1.4),(1.75,r,.6),(2.5,r+(7 if c%2 else 0),.8),(3.5,r+(12 if c%4<3 else 5),.4)): baj.pon(t+g*b,lp(sub(m-12 if m>44 else m,d*b,1.9),700),.62)
        for j,m in enumerate(ac): tec.pon(t+j*.013,rhodes(m,1.9*b,.8),.15); tec.pon(t+2.5*b+j*.011,rhodes(m,1.1*b,.55),.11)
    FR=[(0,76,1),(1.5,74,.5),(2,72,.5),(2.5,71,1.2),(4,72,.7),(5.5,69,1.6),(8,69,.5),(8.5,72,.5),(9,74,1),(10.5,77,1),(12,76,1.2),(13.5,74,.5),(14,71,1.6)]
    for v in range(4):
        if v in(1,3):
            for g,m,d in FR: mel.pon((v*16+g)*b,rhodes(m+(0 if v==1 else (12 if g>=12 else 0)),d*b,1.0),.17)
    g=baja(bat.n,bom,.45,.22); x=altavoz(bat.x*.8+baj.x*g*.55)+(lp(tec.x,4200)*1.7+eco(mel.x,.75*b,.4)*2.1)*(.6+.4*g); crj=lp(hp(rng.normal(size=bat.n),900),5000); return x+.006*crj/abs(crj).max()*6

def entreno(S):                 # 140 ppm a medio tiempo, fa# menor: cencerros, 808 y discos
    b=60/140; P=[Pista(32*4*b) for _ in range(4)]; bat,baj,cen,pad=P; bom=[]
    disco=[S['disco%d'%i][int(.155*R):] for i in range(5)]
    F=[(0,66),(.75,66),(1.5,69),(2,68),(2.75,66),(3.5,61),(4,64),(4.75,64),(5.5,66),(6,61),(7,59),(7.5,61),
       (8,66),(8.75,66),(9.5,69),(10,71),(10.75,69),(11.5,68),(12,64),(12.75,66),(13.5,68),(14,64),(14.5,61),(15,59),(15.5,56)]
    RA=[30,30,26,28]
    for c in range(32):
        t=c*4*b; z=c//8; r=RA[(c//2)%4] if z!=0 else RA[(c//2)%4]
        if z>0 or c>=4:
            pat=[(0,0,1.4),(1.5,0,.9),(2.5,12 if c%4==3 else 0,1.3)] if c%2==0 else [(0,0,.9),(.75,0,.7),(2.75,7 if c%4==1 else 5,1.1)]
            for g,s,d in pat: baj.pon(t+g*b,sub(r+s,d*b,3.2,r+s+12 if g==0 else None),.62); bat.pon(t+g*b,bombo(46,150,.17,.35),.85); bom.append(t+g*b)
            bat.pon(t+2*b,caja(200,.16),.55); bat.pon(t+2*b,disco[1],.30)
        else: bat.pon(t+2*b,disco[1],.34); bat.pon(t,disco[0],.3)
        if z>0:
            for i in range(8):
                bat.pon(t+i*.5*b,plato(.02),.15 if i%2 else .2)
            if c%2: [bat.pon(t+3*b+i*b/6,plato(.012),.09+.02*i) for i in range(6)]
        if c%8==7: [bat.pon(t+(2.5+.25*i)*b,disco[4-min(i,4)],.16+.05*i) for i in range(6)]
        for i,m in enumerate((r+24,r+31,r+36)): 
            n=int(4*b*R); k=np.arange(n)/R; q=((k*hz(m))%1-.5)+((k*hz(m)*1.006)%1-.5); pad.pon(t,lp(q,500+500*(z==2))*np.minimum(k*2,1)*np.minimum(1,(4*b-k)*4),.05)
    for v in range(8):
        if v==4: continue       # un respiro antes de volver
        for g,m in F:
            if v==0 and g>=8: continue
            cen.pon((v*16+g)*b,cencerro(m+(12 if v in(5,7) and g>=8 else 0)),.5 if v else .36)
    g=baja(bat.n,bom,.55,.2); return altavoz(bat.x*.8+baj.x*(.55+.45*g)*.6)+eco(cen.x,.75*b,.32)*(.5+.5*g)*1.25+pad.x*g*2.2
if __name__=='__main__':
    a=guarda(menu(K.hierro()),'romfs/menu.pcm',.62); b=guarda(entreno(K.placas() if 0 else K.hierro()),'romfs/entreno.pcm',.72)
    if len(sys.argv)>1:
        for n,y in(('Menu',a),('Entreno',b)): (np.clip(np.concatenate([y,y[:SAL*6]]),-1,1)*32767).astype('<i2').tofile(f'{sys.argv[1]}/{n}.raw')
