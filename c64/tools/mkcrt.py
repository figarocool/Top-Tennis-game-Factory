
import struct,os,pickle
B=pickle.load(open('build/banks.pkl','rb')); B[0]=open('build/boot.bin','rb').read(); g=open(os.environ.get('GAME','build/game.bin'),'rb').read(); assert len(g)<=0x7800,len(g)
for k in range(4): B[1+k]=g[k*8192:k*8192+8192]
L=open('build/layout.inc').read(); mb=int(L.split('\nMENUBANK=')[1].split()[0]); mf=os.environ.get('MENU','build/menu.bin'); B[mb]=open(mf,'rb').read() if os.path.exists(mf) else b''; mb2=int(L.split('MENUBANK2=')[1].split()[0]); B[mb2]=open('build/menu2.bin','rb').read() if os.path.exists('build/menu2.bin') else b''; assert max(B)<128,max(B)
n=128; out=b'C64 CARTRIDGE   '+struct.pack('>IHHBB6x',64,0x100,19,0,1)+b'TOP TENNIS'.ljust(32,b'\0')
for b in range(n): d=B.get(b,b'').ljust(8192,b'\xff'); assert len(d)==8192,(b,len(d)); out+=b'CHIP'+struct.pack('>IHHHH',8208,0,b,0x8000,8192)+d
open(os.environ['OUT'],'wb').write(out); print('program',len(g),'bytes; highest bank',max(B))
