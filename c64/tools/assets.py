"""Reads the original Top Tennis assets (PBM/CBE/PAL) and the sprite-id table."""
import sys, os, struct, numpy as np
ROOT=os.path.abspath(os.path.join(os.path.dirname(__file__),'..','..'))
sys.path.insert(0,os.path.join(ROOT,'tools')); import cbe
L=os.path.join(ROOT,'c64','build','orig')                # unpacked there by make-c64.py
D=L if os.path.exists(L) else os.path.join(ROOT,'data')
DS=os.path.join(L,'ds.bin') if os.path.exists(L) else os.path.join(ROOT,'re','ds.bin')
def rd(p): return open(os.path.join(D,p.replace('\\','/')),'rb').read()
def pal(n): return (np.frombuffer(rd(n)[:768],np.uint8).reshape(256,3).astype(int)*255//63)
def pbm(n):
    d=rd(n); wb,h=d[0],d[1]; im=np.zeros((h,wb*4),np.uint8)
    for p in range(4): im[:,p::4]=np.frombuffer(d[2+p*wb*h:2+(p+1)*wb*h],np.uint8).reshape(h,wb)
    return im
def spr(n):
    d=rd(n); w,h=d[0]*4,d[1]; _,pts=cbe.to_pixels(d); im=np.full((h,w),-1,int)
    for (x,y),v in pts.items():
        if 0<=x<w and 0<=y<h: im[y,x]=v
    return im
def names():
    ds=open(DS,'rb').read(); s=lambda o: ds[o:ds.index(b'\0',o)].decode()
    out={2:s(0x31ca)}; o=0x32e4
    for fam in range(68):
        n=s(o); o+=len(n)+1; b=(fam%34+1)*10+(fam//34)*400; i=n.rfind('.')
        for k in range(10):
            f=n[:i-1]+str(k)+n[i:]
            if os.path.exists(os.path.join(D,f.replace('\\','/'))): out[b+k]=f
    n=s(0x3243); i=n.rfind('.')
    for k in range(7): out[790+k]=n[:i-1]+str(k+1)+n[i:]
    return out
