"""Builds every ROM bank of the game cartridge and the assembler tables that describe them."""
from convert import *
from multi import multi,best
from screens import *
from assets import *
import gentables, struct, math
RATE=985248/152
ds=open(DS,'rb').read(); z=lambda o: ds[o:ds.index(b'\0',o)].decode('latin1')
SNDP=[0,0x1a,0x2f,0x43,0x56,0x6d,0x80,0x97,0xae,0xc6,0xdd,0xf4,0x10b,0x122,0x139,0x150,0x167,0x17e,0x195,0x1ac,0x1c3,0x1da,0x1f1,0x208,0x21f,0x237,0x24e,0x265,0x27c,0x292,0x2aa]
def voice(i):
    if i in(0,1,2,3,4,6,9): return b''
    d=np.frombuffer(rd(z(SNDP[i])),np.uint8).astype(float)-128; n=len(d); m=int(n*RATE/22050)
    F=np.fft.rfft(d); G=np.zeros(m//2+1,complex); k=min(len(G),int(.46*RATE/22050*n)); G[:k]=F[:k]; y=np.fft.irfft(G,m)*m/n
    y=y/(np.percentile(abs(y),99.7)+1e-9)*7.4; e=np.random.default_rng(i).random(m)-.5
    v=np.clip(np.round(y+7.5+e*.5),0,15).astype(np.uint8); last=np.where(abs(v.astype(int)-7.5)>1.5)[0]; v=v[:last[-1]+200]
    if i in(7,8): v=v[:int(RATE*2.2)]
    p=min(255*256,len(v)); return v[:p].tobytes()+bytes([8])*(-p%256)
def tune(f,mute):
    d=rd(f'DATA/SOUND/{f}.MOF'); n,ln=d[0x2d],d[0x2e]|d[0x2f]<<8; tr=[bytearray(d[0x3f2+c*ln:0x3f2+(c+1)*ln]) for c in range(n)]
    if mute is not None: tr[mute]=bytearray(ln)
    order=sorted(range(n),key=lambda c:-sum(1 for v in tr[c][1::2] if v)) if f!='TUNE2' else [0,1,3,2]
    o=bytearray()
    for r in range(ln//2):
        a=[(tr[c][r*2+1],tr[c][r*2]) for c in order]; a+= [(0,0)]*(4-len(a)); three=[a[0],a[1],a[2] if a[2][0] else a[3]]
        for nn,ins in three: o+=bytes([nn,ins&15])
    print(f,'tracks',n,'rows',ln//2); return bytes(o)
def main():
    small_tables(); gentables.build(); ids=gentables.ids; B={}
    H=[min(65535,math.floor(math.sin(a*0.017453292519943295)*65536+.5)) for a in range(181)]
    open(OUT+'/sin.bin','wb').write(bytes(h&255 for h in H)+bytes(h>>8 for h in H))
    N[9001]='DATA/BACKGND/MACHINEU.CBE'; allf=ids+[9001]+[i+400 for i in ids]+[9001]
    with ProcessPoolExecutor() as ex:
        pics=[ex.submit(make,k) for k in range(len(SCREENS))]
        cs=list(ex.map(sheetcity,range(12)))
        fr=list(ex.map(boxes,allf,chunksize=16)); vo=list(ex.map(voice,range(31))); pics=[p.result() for p in pics]
    P=5; M=P+len(pics); CR=M+(len(pics)+7)//8; F=CR+(len(pics)+7)//8; V=F+24; scr=b''; crs=b''
    bgs=[p[2] if len(p)>2 else 0 for p in pics]
    for i,(im,q,*_) in enumerate(pics): bm,sc=q[:2]; pv=q[-1]; B[P+i]=bm; scr+=sc+bytes(24); crs+=(q[2] if len(q)==4 else bytes(1000))+bytes(24); Image.fromarray(np.hstack([im.astype(np.uint8),pv])).save(f'{OUT}/pic{i:02d}.png')
    for k in range(0,len(scr),8192): B[M+k//8192]=scr[k:k+8192]; B[CR+k//8192]=crs[k:k+8192]
    for n,x in enumerate(fr): b=F+n//20; B[b]=B.get(b,b'')+x[1]
    miss=sum(x[2] for x in fr)/sum(x[3] for x in fr); blob=b''; vb=[];vp=[];vl=[]
    for v in vo: o=len(blob); vb.append(V+o//8192); vp.append(0x80+(o%8192)//256); vl.append(len(v)//256); blob+=v
    for k in range(0,len(blob),8192): B[V+k//8192]=blob[k:k+8192]
    U=V+(len(blob)+8191)//8192; t=[tune('TUNE2',None),tune('YOUWIN',1)]; X=U+2
    for k in(0,1): B[U+k]=t[k]; assert len(t[k])<=8192
    # text data: 64 names of 18 characters, seeds
    nm=b''.join(ds[0x1074+i*19:0x1074+i*19+18].split(b'\0')[0].ljust(18) for i in range(64)); B[X]=nm+ds[0xf70:0xf70+64]; assert len(nm)==1152; B[X]=B[X].ljust(0x600,b'\0')+fonts()+b''.join(sign(pics[1+i][1],pics[1+i][2]) for i in range(4)); assert len(B[X])==0xe00+640
    Y=X+2; k=Y; B[k]=b''; db=[]; do=[]                # draw sheet backgrounds: a run never crosses a bank
    for c in cs:
        for n,r in enumerate(c):
            if len(B[k])+len(r)>8192: k+=1; B[k]=b''
            if n==0: db.append(k); do.append(len(B[k]))
            B[k]+=r
    b=lambda n,v: f'{n}: .byte '+','.join(map(str,v))+'\n'
    open(OUT+'/layout.inc','w').write(f'MENUBANK2={k+1}\nPICBANK={P}\nMATBANK={M}\nCRAMBANK={CR}\nFRAMEBANK={F}\nFONTBANK={X}\nFONT1=$8600\nFONT2=$8900\nFONT3=$8C00\nMENUBANK={X+1}\n')
    open(OUT+'/data.inc','w').write(b('voicebank',vb)+b('voicepage',vp)+b('voicelen',vl)+b('picback',bgs)+b('picz0',[0x18 if s[2][0] else 8 for s in SCREENS])+b('picz1',[s[2][1] for s in SCREENS])+b('picz2',[s[2][2] for s in SCREENS])
        +b('tunelo',[0,0])+b('tunehi',[128,128])+b('tunebank',[U,U+1])+b('tunelenlo',[len(x)//6&255 for x in t])+b('tunelenhi',[len(x)//6>>8 for x in t]))
    R=runs(); open(OUT+'/rom.h','w').write(f'#define NAMEBANK {X}\n#define SIGNOFF 0xE00\n#define MENUBANK {X+1}\n#define MENUBANK2 {k+1}\n#define DRAWBANKS '+','.join(map(str,db))+'\n#define DRAWOFFS '+','.join(map(str,do))+'\n#define DRAWRUNS '+','.join(str(v) for r in R for v in r)+'\n')
    import pickle; pickle.dump(B,open(OUT+'/banks.pkl','wb')); print('banks used',max(B)+1,'uncovered %.1f%%'%(100*miss),'voices KB',len(blob)//1024)
if __name__=='__main__': main()
