"""Tables shared by the PC test and the C64 build: build/tables.h"""
from assets import *
import math
OUT=os.path.join(ROOT,'c64','build'); ds=open(DS,'rb').read(); N=names()
u16=lambda o: ds[o]|ds[o+1]<<8
ids=sorted(i for i in N if 10<=i<360); blue=[i for i in ids if i+400 in N]
assert ids==blue, set(ids)^set(blue)
def fr(base): return [ids.index(v) if (v:=u16(base+e*2)) in ids else 255 for e in range(641)]
def arr(t,n,v): return f'const {t} {n}[{len(v)}]={{'+','.join(str(x)+('u' if t=='u16' else '') for x in v)+'};\n'
def build():
    assert len(ids)<255,len(ids); s='/* generated from the local original data */\n'
    s+=arr('u8','t_ticks',ds[0x2f3:0x333])+arr('s8','t_mx',[(b^128)-128 for b in ds[0x333:0x373]])+arr('s8','t_my',[(b^128)-128 for b in ds[0x373:0x3b3]])
    s+=arr('u8','t_near',fr(0x39e))+arr('u8','t_far',fr(0x88a))
    s+=arr('s16','t_startx',[u16(0xd88+p*4) for p in range(17)])+arr('s16','t_starty',[u16(0xd8a+p*4) for p in range(17)])
    s+=arr('u8','t_startanim',ds[0xdcb:0xdcb+17])+arr('u8','t_swap',ds[0xdd8:0xdd8+30])
    s+=arr('u8','t_halfw1',[spr(N[i]).shape[1]//2 for i in ids])+arr('u8','t_halfw2',[spr(N[i+400]).shape[1]//2 for i in ids])
    H=[math.floor(math.sin(a*0.017453292519943295)*65536+.5) for a in range(181)]
    s+=arr('u16','t_sin',[min(h,65535) for h in H])
    k=math.floor(19/69*65536+.5); s+=arr('s8','t_line',[(k*(n-100)+32768)>>16 for n in range(256)])
    s+=arr('u16','t_mul10',[i*10 for i in range(64)])
    open(OUT+'/ids.c','w').write('unsigned short core_ids[]={'+','.join(map(str,ids))+'};\n')
    open(OUT+'/tables.h','w').write(s); print('sprites per colour',len(ids),'missing near',sum(v==255 for v in fr(0x39e)[11:]),'sin90',H[90],[a for a in range(181) if H[a]==65535 or H[a]==65536])
if __name__=='__main__': build()
