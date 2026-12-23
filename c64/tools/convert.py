"""Converts the original assets and recorded points into cartridge banks for the C64 demo."""
from assets import *
from PIL import Image, ImageDraw
from concurrent.futures import ProcessPoolExecutor
import itertools
OUT=os.path.join(ROOT,'c64','build'); TR=os.path.join(ROOT,'c64','data-traces')
X0,Y0=50,38                      # fixed 320x200 window on the 416x300 court, 1:1 pixels
C64=np.array([list(bytes.fromhex(c)) for c in '000000 ffffff 96282e 5bd6ce 9f2dad 41b936 2724c4 eff347 9f4815 5e3500 da5f66 474747 787878 91ff84 6864ff aeaeae'.split()],float)      # colodore.com palette
def lab(c):
    c=np.asarray(c,float)/255; c=np.where(c>.04045,((c+.055)/1.055)**2.4,c/12.92)
    x=c@np.array([[.4124,.2126,.0193],[.3576,.7152,.1192],[.1805,.0722,.9505]])/np.array([.9505,1,1.089])
    f=np.where(x>.008856,np.cbrt(x),7.787*x+16/116)
    return np.stack([116*f[...,1]-16,500*(f[...,0]-f[...,1]),200*(f[...,1]-f[...,2])],-1)
L=lab(C64); B=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16+1/32
def hires(rgb,lam,cols=range(16)):
    """2 colours per 8x8 cell, ordered dither. -> bitmap, screen, preview"""
    T=lab(rgb).reshape(25,8,40,8,3).transpose(0,2,1,3,4).reshape(1000,64,3); th=np.tile(B,(2,2)).reshape(64)
    best=np.full(1000,1e18); bits=np.zeros((1000,64),bool); scr=np.zeros(1000,np.uint8)
    for a,b in itertools.combinations(cols,2):
        d=L[b]-L[a]; n=(d*d).sum(); t=np.clip(((T-L[a])@d)/n,0,1)
        e=(((T-(L[a]+t[...,None]*d))**2).sum(-1)+lam*t*(1-t)*n).sum(1); m=e<best
        best[m]=e[m]; bits[m]=t[m]>th; scr[m]=b<<4|a
    pv=C64[np.where(bits,(scr>>4)[:,None],(scr&15)[:,None])].reshape(25,40,8,8,3).transpose(0,2,1,3,4).reshape(200,320,3)
    return np.packbits(bits,axis=1).tobytes(),scr.tobytes(),pv.astype(np.uint8)
MIX=[(10,12,.55),(5,12,.46),(12,5,.12),(14,12,.45)]       # two colours of nearly the same brightness, so that the surface looks even
NEAR=[(10,0,0),(5,0,0),(12,0,0),(14,0,0)]                  # next to lines and net: colour, dots of white, dots of dark: none
def court(i,mix=None,near=None):
    p=pal('DATA/PAL/'+['SORRA','HARDCOUR','HERBA','INDOOR'][i]+'.PAL')
    bg=np.vstack([pbm(f'DATA/BACKGND/PISTA_{i+1}{c}.PBM') for c in 'AB']); net=spr('DATA/BACKGND/XARXA2.CBE'); h,w=net.shape
    y=153-h; r=bg[y:153,25:25+w]; r[net>=0]=net[net>=0]
    im=p[bg[Y0:Y0+200,X0:X0+320]]
    A,Bc,share=MIX[i]
    if mix: A,Bc,share=mix
    nm=np.zeros((300,416),bool); nm[y:153,25:25+w]=net>=0
    near=near or NEAR[i]
    return im,flat_court(im,A,Bc,share,nm[Y0:Y0+200,X0:X0+320],near)
def flat_court(im,A,Bc,share,net,near):
    """Court surface = 2 fixed colours with ordered dither; lines and net = surface colour + one accent."""
    band=hires(im,.1,[2,10,1,8,15]); T=lab(im); base=np.median(T[20:].reshape(-1,3),0)
    acc=((T-base)**2).sum(-1)**.5>24; acc|=net; lum=T[...,0]-base[0]; th=np.tile(B,(50,80))
    tex=np.clip(share-lum*.035,0,.9)>th; idx=np.where(tex,Bc,A)
    use=[A,1,0,11]; q=np.array(use)[((T[:,:,None]-np.stack([base,L[1],L[0],L[11]]))**2).sum(-1).argmin(-1)]
    mate={1:(near[0],near[1]),0:(near[0],near[2]),11:(near[0],near[2])}
    bm=bytearray(8000); sc=bytearray(1000); pv=np.zeros((200,320),int)
    for r in range(25):
        for c in range(40):
            k=r*40+c; sl=(slice(r*8,r*8+8),slice(c*8,c*8+8))
            if r==0: bm[k*8:k*8+8]=band[0][k*8:k*8+8]; sc[k]=band[1][k]; hi,lo=sc[k]>>4,sc[k]&15; bits=np.unpackbits(np.frombuffer(bytes(bm[k*8:k*8+8]),np.uint8)).reshape(8,8)>0
            elif r==1: hi,lo=15,A; bits=np.zeros((8,8),bool); bits[1:4]=True       # foot of the wall: one clean line
            elif acc[sl].sum()<2: hi,lo=Bc,A; bits=tex[sl]
            else:
                w={v:(q[sl]==v).sum() for v in use}; top=sorted(use,key=lambda v:-w[v])[:2]
                if net[sl].sum()>=34:                         # the net stays in one piece: its thread is always there
                    q[sl]=np.where(q[sl]==0,11,q[sl]); top=[1,11] if w[1]>=14 else [11,A]
                if w[1]>=4 and 1 not in top and net[sl].sum()<34: top[1]=1
                if A in top:
                    hi=top[0] if top[1]==A else top[1]; lo,f=mate[hi]; bits=(q[sl]==hi)|((q[sl]==A)&(f-lum[sl]*.02*(hi==1)>th[sl])&(f>0))
                    bits|=(q[sl]!=A)&(q[sl]!=hi)&(((L[q[sl]]-L[hi])**2).sum(-1)<((L[q[sl]]-L[lo])**2).sum(-1))
                    bm[k*8:k*8+8]=np.packbits(bits,axis=1).tobytes(); sc[k]=hi<<4|lo; pv[sl]=np.where(bits,hi,lo); continue
                hi,lo=top; D=((L[q[sl]][:,:,None]-L[[hi,lo]])**2).sum(-1); bits=D[...,0]<D[...,1]
            bm[k*8:k*8+8]=np.packbits(bits,axis=1).tobytes(); sc[k]=hi<<4|lo; pv[sl]=np.where(bits,hi,lo)
    return bytes(bm),bytes(sc),C64[pv].astype(np.uint8)
def title():
    im=Image.fromarray(p_title().astype(np.uint8)); d=ImageDraw.Draw(im); d.rectangle((0,184,319,199),fill=(0,0,0))
    d.fontmode='1'; d.text((160,192),'PROVA C64  -  SPAZIO O FUOCO PER INIZIARE',fill=(255,255,255),anchor='mm'); im=np.array(im); return im,hires(im,.35,[0,11,12,15,1,2,9,7])
def p_title(): return pal('DATA/PAL/MENUMAIN.PAL')[pbm('DATA/BACKGND/MENUMAI2.PBM')[:200,:320]]
N=names(); PP=pal('DATA/PAL/SORRA.PAL')
def boxes(i):
    """Cover one player frame with 6 single-colour hires sprites (greedy)."""
    s=spr(N[i]); s=np.pad(s,((max(0,42-s.shape[0]),0),(0,max(0,24-s.shape[1]))),constant_values=-1); h,w=s.shape
    use=[0,1,6,14,3,11,12,15,10,9]; q=np.full(s.shape,-1); m=s>=0
    q[m]=np.array(use)[((lab(PP[s[m]])[:,None]-L[use])**2).sum(-1).argmin(1)]
    c=PP[np.maximum(s,0)]; bl=m&(c[...,2]-c[...,0]>45); q[bl]=np.where(c[bl].sum(-1)>470,3,np.where(c[bl].sum(-1)>300,14,6))   # the shirt is light blue
    wh=m&(c.min(-1)>135)&(np.arange(h)[:,None]<h-20)&(np.arange(h)[:,None]>=h-44)&(i>=0); q[wh]=1    # white shirts stay white on the far side too
    left=m.copy(); data=b''; pos=[]; rows=np.where(m.any(1))[0]; top=min(rows[0],h-21)
    D=((L[:,None]-L[None])**2).sum(-1)**.5
    for k in range(6):
        best=(-1,)
        for c in use:
            gain=np.where(left,np.maximum(0,60-2*D[np.maximum(q,0),c]),0)
            I=np.pad(gain.cumsum(0).cumsum(1),((1,0),(1,0)))
            G=I[21:,24:]-I[:-21,24:]-I[21:,:-24]+I[:-21,:-24]; G=G[top:]
            j=np.unravel_index(G.argmax(),G.shape)
            if G[j]>best[0]: best=(G[j],c,j[0]+top,j[1])
        g,c,y,x=best; sub=left[y:y+21,x:x+24]&(D[np.maximum(q[y:y+21,x:x+24],0),c]<30)
        if g<=0: sub[:]=False
        data+=np.packbits(sub,axis=1).tobytes()+b'\0'; pos+=[x,h-y,c]; left[y:y+21,x:x+24]&=~sub
    return i,data+bytes(pos),int(left.sum()),int(m.sum()),h-top
def small_tables():
    """build/freq.bin: SID frequency of every note; build/ball.bin: ball and shadow sprites."""
    ds=open(DS,'rb').read()
    def r48(b): return 0 if not b[0] else (1+(int.from_bytes(b[1:6],'little')&((1<<39)-1))/2**39)*2.0**(b[0]-129)
    lo=bytearray(256);hi=bytearray(256)
    for v in range(256):
        n=min(max(v&15,1),12); o=min((v>>4)+3,8); u=int(r48(ds[0x3bba+(o*12+n)*6:][:6])*2.0**(21-o)/49716); hz=(u>>2&1023)*49716/2.0**(20-(o&7))
        f=min(65535,round(hz*16777216/985248)); lo[v]=f&255; hi[v]=f>>8
        if v in(0x11,0x31,0x3a): print('note %02x = %.1f Hz'%(v,hz))
    open(OUT+'/freq.bin','wb').write(lo+hi)
    ball=spr(N[790]); sh=spr(N[2]); print('ball',ball.shape,'shadow',sh.shape)
    o=b''
    for s in(ball,sh):
        g=np.zeros((21,24),bool); g[:min(21,s.shape[0]),:min(24,s.shape[1])]=s[:21,:24]>=0; o+=np.packbits(g,axis=1).tobytes()+b'\0'
    open(OUT+'/ball.bin','wb').write(o)
