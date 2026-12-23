"""Every full screen of the game: which picture, and which text rows of it are high resolution (sharp text) or multicolour."""
from courtmc import *
import functools
def load(n,p=None):
    im=pal(f'DATA/PAL/{p or n}.PAL')[pbm(f'DATA/BACKGND/{n}.PBM')]; b=np.zeros((200,320,3),int); h,w=min(200,im.shape[0]),min(320,im.shape[1]); b[:h,:w]=im[:h,:w]; return b
CITY=['SYDNEY','MELBOURN','SANFRAN','TOKIO','BARCELON','PARIS','LONDRES','MONTREAL','NEWYORK','ESTOCOLM','MOSCU','FRANKFUR']
def zoned(im,z,key=None,mono=None):
    """z = (multicolour at the top?, row of the first change, row of the second change)"""
    hi=[bool(z[0])==(sum(r>=k for k in z[1:])%2==1) for r in range(25)]
    m=best(im,key) if not all(hi) else None; h=hires(im,.12,mono or range(16)) if any(hi) else None
    bm=sc=b''; cr=m[2] if m else bytes(1000); pv=np.zeros((200,320,3),np.uint8)
    for r in range(25): q=h if hi[r] else m; bm+=q[0][r*320:r*320+320]; sc+=q[1][r*40:r*40+40]; pv[r*8:r*8+8]=q[-1][r*8:r*8+8]
    return bm,sc,cr,pv
def title():
    im=p_title(); r,g,b_=[im[:,:,i].astype(int) for i in range(3)]; key=np.full((200,320),-1); up=np.arange(200)[:,None]<72
    red=up&(r>95)&(r>g*2)&(r>b_*2); key[red]=np.where(r[red]>195,10,2); key[up&(r>110)&(g>100)&(b_*2<g)]=7; return im,key
def credits():
    im=load('CREDITS'); r,g,b=[im[:,:,i].astype(int) for i in range(3)]; key=np.full((200,320),-1); top=np.arange(200)[:,None]<76; on=(np.maximum(r,g)>120)|(top&(b>120)); col=np.where(top&(b>r)&(b>g*1.1),14,np.where(r>g*1.5,10,np.where(b>120,3,5)))
    text=np.zeros((200,320),bool); text[:,80:]=True; text[76:]=True; im[text&on]=C64[col[text&on]]; im[text&~on]=0; key[text]=np.where(on,col,0)[text]; key[:,:80][:76]=-1; return im,key
def versus(k):
    n=CITY[k][:7]+'2' if len(CITY[k])>=7 else CITY[k][:-1]+'2'
    if not os.path.exists(os.path.join(D,f'DATA/BACKGND/{n}.PBM')): n=[f[:-4] for f in os.listdir(os.path.join(D,'DATA/BACKGND')) if f.endswith('2.PBM') and f[:4]==CITY[k][:4]][0]
    im=load(n); o=pbm('DATA/BACKGND/VERSUS.PBM')[:200]; p=pal('DATA/PAL/%s.PAL'%n); im[:o.shape[0]][o>0]=p[o[o>0]]; return im
# name -> (loader, zones)
SCREENS=[('MAIN',lambda:title(),(1,12,24))]+[(f'COURT{i}',i,(1,25,25)) for i in range(4)]+[(n,functools.partial(load,n),(0,1,22)) for n in CITY]+[
 ('WIN',lambda:load('YOUWIN'),(1,22,25)),('PLAY',lambda:load('MENUPLA2','MENUPLAY'),(1,5,20)),('TOUR',lambda:load('MENUTOUR'),(0,16,25)),('SEASON',lambda:load('MENUSEAS'),(1,12,17)),
 ('TRAIN',lambda:load('MENUTRAI'),(1,6,17)),('OPTIONS',lambda:load('MENUOPT'),(1,3,18)),('CREDITS',credits,(1,7,25)),('LOGO',lambda:load('TGFLOGO'),(0,25,25)),('BYDOLPH',lambda:load('PRESENT2'),(1,25,25))]+[
 (f'VS{k}',functools.partial(versus,k),(0,13,24)) for k in range(12)]+[('RANK',None,(0,25,25)),('DRAW',None,(0,25,25)),('MACH',lambda:load('MENUMACH'),(0,25,25)),('HOF',lambda:load('HFAME'),(0,25,25))]
def cells(bits,fg,bg):
    """hires picture from a 200x320 bit map and 25x40 colour cells"""
    b=np.asarray(bits,np.uint8); bm=np.packbits(b.reshape(25,8,40,8).transpose(0,2,1,3).reshape(-1,8),axis=1).tobytes(); up=lambda a:np.asarray(a).repeat(8,0).repeat(8,1)
    return bm,bytes((np.asarray(fg)<<4|np.asarray(bg)).astype(np.uint8).reshape(-1)),bytes(1000),C64[np.where(b>0,up(fg),up(bg))].astype(np.uint8)
def ranking():
    im=load('RANKING'); bits=np.zeros((200,320),int); fg=np.full((25,40),7); bg=np.full((25,40),2); lum=im.sum(-1)
    m=im.reshape(25,8,40,8,3).mean((1,3)); bg[m[...,0]<115]=9; bg[m[...,0]<60]=0; bg[0]=6; fg[0]=3; bits[1:6]=lum[1:6]>330; bits[7:,160]=1; return im,cells(bits,fg,bg)
def city2(k):
    n=[f[:-4] for f in os.listdir(os.path.join(D,'DATA/BACKGND')) if f.endswith('2.PBM') and f[:4]==(CITY[k][:4] if CITY[k]!='SANFRAN' else 'SANF')][0]; return pbm(f'DATA/BACKGND/{n}.PBM')[:200,:320],pal(f'DATA/PAL/{n}.PAL')
def sheetparts(k):
    a,p=city2(k); o=pbm('DATA/BACKGND/QUADRE.PBM')[:200]; im=p[np.where(o>0,o,a)]; c=p[o]; red=(o>0)&(c[...,0]>c[...,2]); blue=(o>0)&(c[...,2]>c[...,0]); return im,red.reshape(25,8,40,8).mean((1,3))>.3,blue
def drawsheet():
    im,k,blue=sheetparts(0); return im,cells(np.zeros((200,320)),np.where(k,13,0),np.where(k,2,0))
def runs():
    """cells of the draw sheet that show the city: (row, column, count), at most 31 together"""
    k=sheetparts(0)[1]; o=[]
    for y in range(25):
        x=0
        while x<40:
            if k[y,x]: x+=1; continue
            n=1
            while x+n<40 and n<31 and not k[y,x+n]: n+=1
            o.append((y,x,n)); x+=n
    return o
def sheetcity(k):
    """bitmap + matrix of those cells for one city, one piece per run"""
    im,_,blue=sheetparts(k); im=im.copy(); im[blue]=C64[14]; bm,sc,_=hires(im,.12)
    return [bm[(y*40+x)*8:(y*40+x+n)*8]+sc[y*40+x:y*40+x+n] for y,x,n in runs()]
def fonts():
    """Offsets $600: 8x8 text, $900: scoreboard letters, $C00: 5x5 letters (5 bytes each)"""
    g=rd('DATA/MYFONT.FNT'); s=rd('DATA/SCORE.FNT'); t=rd('DATA/FONT5X5.FNT'); rv=lambda v:int(format(v,'08b')[::-1],2); mesh=bytes([0xaa,0x55]*4)
    a=b''.join(bytes(rv(g[4+c*14+r]) for r in (2,3,5,6,7,8,10))+b'\0' for c in range(95))+mesh
    b=b''.join(b'\0'+bytes(rv(s[4+(c+27)*7+r]) if c else 0 for r in range(7)) for c in range(95))+mesh
    d=b''.join(bytes(rv(t[4+(c+27)*5+r]) if c else 0 for r in range(5)) for c in range(96)); return a+b+d.ljust(512,b'\0')
def make(k):
    n,f,z=SCREENS[k]
    if n[:5]=='COURT': im,q,bg,_=courtmc(f); return im,q,bg,z
    if n=='RANK': return ranking()+(0,z)
    if n=='DRAW': return drawsheet()+(0,z)
    r=f(); im,key=r if isinstance(r,tuple) else (r,None); return im,zoned(im,z,key),0,z
