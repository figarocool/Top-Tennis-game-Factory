"""Full-screen pictures in multicolour bitmap mode: 160x200, black + 3 free colours in every 4x8 cell."""
from convert import *
def _lin(c): c=np.asarray(c,float)/255; return np.where(c>.04045,((c+.055)/1.055)**2.4,c/12.92)
def _unl(v): return 255*np.where(v>.0031308,1.055*np.maximum(v,1e-9)**(1/2.4)-.055,v*12.92)
BAY=np.array([[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]])/16+1/32
def multi(rgb,sat=1.2,lam=.05,wc=1.3,key=None,lum=None):
    """-> bitmap, screen, colour RAM, preview. key: 200x320 colour numbers to force, -1 = free"""
    im=_unl((_lin(rgb[:,::2])+_lin(rgb[:,1::2]))/2); im=np.round(im/6)*6
    pal,ix=np.unique(im.astype(int).reshape(-1,3),axis=0,return_inverse=True); ix=ix.reshape(200,160); g=pal.astype(float); y=g@[.299,.587,.114]
    g=np.clip(y[:,None]+(g-y[:,None])*sat,0,255); W=np.array([1,wc,wc]); T=lab(g)*W; PL=_lin(C64); lev=np.linspace(0,1,9); n=len(pal)
    pr=list(itertools.combinations(range(16),2)); pe=np.zeros((120,n)); pk=np.zeros((120,n),int)
    for j,(a,b) in enumerate(pr):
        M=lab(_unl(PL[a]*(1-lev[:,None])+PL[b]*lev[:,None]))*W; e=((T[:,None]-M)**2).sum(-1)+(lam*((L[a]-L[b])**2).sum() if lum is None else lam*((L[a]-L[b])[1:]**2).sum()+lum*(L[a]-L[b])[0]**2)*lev*(1-lev); pe[j]=e.min(1); pk[j]=e.argmin(1)
    pi={p:j for j,p in enumerate(pr)}
    cell=ix.reshape(25,8,40,4).transpose(0,2,1,3).reshape(1000,32); H=np.zeros((1000,n)); np.add.at(H,(np.arange(1000)[:,None],cell),1)
    co=[(0,)+c for c in itertools.combinations(range(1,16),3)]; E=np.stack([H@np.min([pe[pi[p]] for p in itertools.combinations(c,2)],0) for c in co])
    if key is not None:
        kc=key[:,::2].reshape(25,8,40,4).transpose(0,2,1,3).reshape(1000,32)
        for i,c in enumerate(co): E[i]+=sum(1e7*(kc==v).any(1) for v in range(1,16) if v not in c)
    w=E.argmin(0); th=np.tile(BAY,(2,1)).reshape(32); bm=bytearray(); sc=bytearray(); cr=bytearray(); pv=np.zeros((1000,32),int)
    for k in range(1000):
        c=co[w[k]]; ps=[pi[p] for p in itertools.combinations(c,2)]; q=np.array(ps)[np.argmin(pe[ps][:,cell[k]],0)]
        v=np.where(lev[pk[q,cell[k]]]>th,np.array(pr)[q,1],np.array(pr)[q,0])
        if key is not None: v=np.where(kc[k]>=0,kc[k],v)
        pv[k]=v; code=np.array([c.index(t) for t in v]).reshape(8,4); bm+=bytes((code@[64,16,4,1]).astype(np.uint8)); sc.append(c[1]<<4|c[2]); cr.append(c[3])
    pv=C64[pv.reshape(25,40,8,4).transpose(0,2,1,3).reshape(200,160)].repeat(2,1).astype(np.uint8)
    return bytes(bm),bytes(sc),bytes(cr),pv
def best(rgb,key=None):
    """Of a few settings take the one nearest to the original at viewing distance, with as little grain as possible."""
    from PIL import ImageFilter
    bl=lambda a: lab(np.asarray(Image.fromarray(np.asarray(a).astype(np.uint8)).filter(ImageFilter.GaussianBlur(2.5)))); o=bl(rgb); r=[]
    for sat,wc,lum in [(1.2,1.4,.4),(1.3,1.5,.8),(1.4,1.8,1.5),(1.45,2,2.5)]:
        m=multi(rgb,sat,.05,wc,key=key,lum=lum); b=bl(m[3]); r.append((np.sqrt(((b-o)**2).sum(-1)).mean()+.5*abs(lab(m[3])[...,0]-b[...,0]).mean(),len(r),m))
    return min(r)[2]
