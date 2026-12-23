"""The four courts in multicolour mode: the surface is an even mix of three colours of similar brightness, also next to the lines."""
from multi import *
from multi import _lin,_unl
def netmask():
    net=spr('DATA/BACKGND/XARXA2.CBE'); h,w=net.shape; m=np.zeros((300,416),bool); m[153-h:153,25:25+w]=net>=0; return m[Y0:Y0+200,X0:X0+320]
def mix3(t,only=None):
    """Three colours and their shares: near the wanted colour and near each other in brightness (no visible dots)."""
    lt=lab(t[None])[0]; best_=(1e9,); W=[(i/16,j/16,1-(i+j)/16) for i in range(17) for j in range(17-i)]; W=np.array(W)
    for c in only or itertools.combinations([v for v in range(16) if v not in(0,1,7)],3):
        m=lab(_unl(W@_lin(C64[list(c)]))); e=np.sqrt(((m-lt)**2).sum(1)); l=L[list(c)][:,0]; mu=W@l; sd=np.sqrt(np.maximum(0,W@(l*l)-mu*mu)); q=e+1.1*sd; k=q.argmin()
        if q[k]<best_[0]: best_=(q[k],c,W[k],e[k],sd[k])
    return best_
def top():
    """Rows 0-2: the public and the wall of the original, moved down so that they stay in the fixed window (surface = -1)."""
    im=pal('DATA/PAL/SORRA.PAL')[np.vstack([pbm(f'DATA/BACKGND/PISTA_1{k}.PBM') for k in 'AB'])]; g=np.zeros((24,320,3)); g[:16]=im[9:25,X0:X0+320]; o=[[],[],[]]
    m=multi(np.vstack([g,np.zeros((176,320,3))]),1.2,.05,1.5,lum=.8)[3]; num=((m[:24,::2,None].astype(int)-C64)**2).sum(-1).argmin(-1); th=np.tile(BAY,(6,40))
    for r in range(2):
        for x in range(40): v=num[r*8:r*8+8,x*4:x*4+4]; u=sorted(np.unique(v),key=lambda k:-(v==k).sum())[:3]; w=np.array(u)[((L[v][:,:,None]-L[u])**2).sum(-1).argmin(-1)]; o[r].append((w,[int(k) for k in u]+[0]*(3-len(u))))
    for x in range(40):
        v=np.where(th[16:24,x*4:x*4+4]<.4,2,10); v[0]=15; v[5]=v[6]=15; v[7]=-1; o[2].append((v,[10,2,15]))
    return o
TOP=None
def sign(q,bg):
    """The original OUT! sign laid over rows 12-13, columns 17-24 of a court: 2 x (64 bitmap, 8 matrix, 8 colour RAM)."""
    o=spr('DATA/BACKGND/OUT.CBE')[1:17]>0; m=np.zeros((16,64),bool); m[:,1:61]=o; P=m[:,::2]|m[:,1::2]; bm,sc,cr=q[:3]; out=b''
    for r in range(2):
        B=b'';S=b'';C=b''
        for x in range(8):
            k=(12+r)*40+17+x; by=np.frombuffer(bytes(bm[k*8:k*8+8]),np.uint8); code=(by[:,None]>>np.array([6,4,2,0]))&3; v=np.array([bg,sc[k]>>4,sc[k]&15,cr[k]&15])[code]; p=P[r*8:r*8+8,x*4:x*4+4]
            if p.any():
                n=[int(u) for u in np.unique(v[~p]) if u!=bg]; n=sorted(n,key=lambda u:-(v[~p]==u).sum())[:2]; n+=[0]*(2-len(n)); four=[bg]+n+[4]; near=np.array(four[:1]+[u for u in n if u])
                v=near[((L[v][:,:,None]-L[near])**2).sum(-1).argmin(-1)]; v[p]=4
            else: four=[bg,sc[k]>>4,sc[k]&15,cr[k]&15]
            d=np.array([four.index(int(u)) for u in v.reshape(-1)]).reshape(8,4); B+=bytes((d@[64,16,4,1]).astype(np.uint8)); S+=bytes([four[1]<<4|four[2]]); C+=bytes([four[3]])
        out+=B+S+C
    return out
def courtmc(i):
    global TOP
    TOP=TOP or top()
    im=np.asarray(court(i)[0]).astype(float); T=lab(im); t=np.median(im[20:].reshape(-1,3),0); base=lab(t[None])[0]; q,c,w,e,sd=mix3(t)
    if i==1: c,w=(5,12,14),np.array([.5,.5,0.])            # green: fine two-colour check, no light dots
    o=np.argsort(-w); c=[int(np.array(c)[k]) for k in o]; w=w[o]; far=np.sqrt(((T-base)**2).sum(-1))>24
    white=far&(T[...,0]>base[0]+8); white|=netmask()&(T[...,0]>70); white&=far|netmask(); dark=netmask()&~white; H=white[:,::2]&white[:,1::2]; W2=white[:,::2]|white[:,1::2]; N=np.zeros_like(H); N[:,1:]|=H[:,:-1]; N[:,:-1]|=H[:,1:]; half=W2&~H&~N          # a half-covered pixel counts only where the line has no full one beside it
    prev=np.zeros_like(half); prev[:,1:]=half[:,:-1]; line=H|(half&~prev); D=dark[:,::2].astype(int)+dark[:,1::2]
    th=np.tile(BAY,(50,40)); s=np.where(th<w[0],0,np.where(th<w[0]+w[1],1,2)); col=np.array(c)[s]; bm=bytearray(); sc=bytearray(); cr=bytearray(); pv=np.zeros((200,160),int)
    for r in range(25):
        for x in range(40):
            sl=(slice(r*8,r*8+8),slice(x*4,x*4+4)); v=col[sl].copy()
            if r<3: v,four=TOP[r][x]; four=[c[0]]+four; v=np.where(v<0,c[0],v)
            else:
                d=D[sl]; wh=W2[sl]
                if d.any() and not wh.any(): v[d>0]=11; four=[c[0],c[1],c[2],11]
                elif d.sum()>=8: v[v==c[2]]=c[1]; v[d>0]=11; v[wh]=1; four=[c[0],c[1],1,11]      # net: mesh keeps every thread pixel
                elif line[sl].any(): v[line[sl]]=1; four=[c[0],c[1],c[2],1]      # the surface keeps its three colours up to the line
                else: four=[c[0],c[1],c[2],0]
            pv[sl]=v; code=np.array([four.index(k) for k in v.reshape(-1)]).reshape(8,4); bm+=bytes((code@[64,16,4,1]).astype(np.uint8)); sc.append(four[1]<<4|four[2]); cr.append(four[3])
    return im,(bytes(bm),bytes(sc),bytes(cr),C64[pv].repeat(2,1).astype(np.uint8)),c[0],(c,w,round(float(e),1),round(float(sd),1),_unl(w@_lin(C64[c])).astype(int),t.astype(int))
if __name__=='__main__':
    o=Image.new('RGB',(4*480,600))
    for i in range(4):
        im,m,bg,info=courtmc(i); print(i+1,*info); o.paste(Image.fromarray(im.astype(np.uint8)).resize((480,300)),(i*480,0)); o.paste(Image.fromarray(m[3]).resize((480,300),Image.LANCZOS),(i*480,300))
    o.save(OUT+'/courts.png')
