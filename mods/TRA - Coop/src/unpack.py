import sys,struct,pefile,time
from unicorn import *
from unicorn.x86_const import *
pe=pefile.PE(sys.argv[1]);out=sys.argv[2]
B=pe.OPTIONAL_HEADER.ImageBase;SZ=(pe.OPTIONAL_HEADER.SizeOfImage+0xfff)&~0xfff
u=Uc(UC_ARCH_X86,UC_MODE_32)
u.mem_map(B,SZ);u.mem_write(B,pe.header)
for s in pe.sections:u.mem_write(B+s.VirtualAddress,s.get_data())
ST=0x100000;u.mem_map(ST,0x100000)
API=0x70000000;u.mem_map(API,0x100000);u.mem_write(API,b'\xc3'*0x100000)
TEB=0x7ffd0000;u.mem_map(TEB,0x10000)
HEAP=0x20000000;u.mem_map(HEAP,0x8000000);hp=[HEAP]
names={};rev={};mods={}
def api(n):
  if n not in rev:
    a=API+0x100+16*len(rev);rev[n]=a;names[a]=n
  return rev[n]
def mod(n):
  n=n.lower()
  if n not in mods:mods[n]=API+0x80000+0x100*len(mods)
  return mods[n]
r32=lambda a:struct.unpack('<I',u.mem_read(a,4))[0]
w32=lambda a,v:u.mem_write(a,struct.pack('<I',v&0xffffffff))
def cs(a):
  s=b''
  while True:
    c=bytes(u.mem_read(a,1))
    if c==b'\0':return s.decode('latin1')
    s+=c;a+=1
for d in pe.DIRECTORY_ENTRY_IMPORT:
  for i in d.imports:w32(i.address,api(i.name.decode() if i.name else 'ord%d_%s'%(i.ordinal,d.dll.decode())))
R=dict(eax=UC_X86_REG_EAX,ecx=UC_X86_REG_ECX,edx=UC_X86_REG_EDX,ebx=UC_X86_REG_EBX,esp=UC_X86_REG_ESP,ebp=UC_X86_REG_EBP,esi=UC_X86_REG_ESI,edi=UC_X86_REG_EDI,eip=UC_X86_REG_EIP)
CTX=dict(edi=0x9c,esi=0xa0,ebx=0xa4,edx=0xa8,ecx=0xac,eax=0xb0,ebp=0xb4,eip=0xb8,esp=0xc4)
g=lambda r:u.reg_read(R[r]);p=lambda r,v:u.reg_write(R[r],v&0xffffffff)
NARG=dict(GetProcAddress=2,LoadLibraryA=1,GetModuleHandleA=1,VirtualAlloc=4,VirtualFree=3,VirtualProtect=4)
log=[]
def call(n):
  sp=g('esp');a=[r32(sp+4+4*i) for i in range(4)];ret=1
  if n in('LoadLibraryA','GetModuleHandleA'):ret=mod(cs(a[0])) if a[0] else B
  elif n=='GetProcAddress':
    ret=api(cs(a[1]) if a[1]>0xffff else 'ord%d_%x'%(a[1],a[0]))
  elif n=='VirtualAlloc':
    ret=a[0] if a[0] else hp[0]
    if not a[0]:hp[0]+=(a[1]+0xffff)&~0xffff
  elif n=='VirtualProtect':w32(a[3],0x40)
  elif n not in NARG:return False
  p('eax',ret);p('eip',r32(sp));p('esp',sp+4+4*NARG[n]);return True
stop=[None]
def code(uc,a,s,x):
  if a in names or a==API+8:stop[0]=a;uc.emu_stop()
u.hook_add(UC_HOOK_CODE,code,begin=API,end=API+0x7ffff)
gd=[0]*3
# flat FS via GDT
GDT=0x7ff00000;u.mem_map(GDT,0x1000)
def ent(b,l,ac,fl):return struct.pack('<Q',(l&0xffff)|((b&0xffffff)<<16)|(ac<<40)|(((l>>16)&15)<<48)|(fl<<52)|(((b>>24)&255)<<56))
for i,e in enumerate([ent(0,0,0,0),ent(0,0xfffff,0x9b,0xc),ent(0,0xfffff,0x93,0xc),ent(TEB,0xfffff,0x93,0xc)]):u.mem_write(GDT+8*i,e)
u.reg_write(UC_X86_REG_GDTR,(0,GDT,0x1f,0))
u.reg_write(UC_X86_REG_SS,0x10);u.reg_write(UC_X86_REG_DS,0x10);u.reg_write(UC_X86_REG_ES,0x10);u.reg_write(UC_X86_REG_CS,0x8);u.reg_write(UC_X86_REG_FS,0x18)
w32(TEB,0xffffffff);w32(TEB+0x18,TEB);p('esp',ST+0xf0000);w32(ST+0xf0000,API+8)
pc=B+pe.OPTIONAL_HEADER.AddressOfEntryPoint;t=time.time();CT=ST+0x1000;RECD=ST+0x800
while time.time()-t<100:
  stop[0]=None
  try:u.emu_start(pc,0,timeout=90000000)
  except UcError as e:
    if stop[0] is None:
      ip=g('eip');h=r32(TEB)
      print('exception',e,hex(ip),'handler frame',hex(h))
      if h==0xffffffff:break
      for k,o in CTX.items():w32(CT+o,g(k))
      w32(RECD,0xc0000005);w32(RECD+12,ip)
      sp=g('esp')-0x100
      for v in (0,CT,h,RECD,API+8):sp-=4;w32(sp,v)
      # args order: rec, frame, ctx, disp
      w32(sp+4,RECD);w32(sp+8,h);w32(sp+12,CT);w32(sp+16,0)
      p('esp',sp);pc=r32(h+4);continue
  if stop[0]==API+8:
    print('handler returned',g('eax'))
    for k,o in CTX.items():
      if k!='eip':p(k,r32(CT+o))
    pc=r32(CT+CTX['eip']);continue
  if stop[0] is None:print('stopped',hex(g('eip')));break
  n=names[stop[0]]
  if not call(n):print('OEP reached; first runtime API:',n,'called from',hex(r32(g('esp'))));break
  pc=g('eip')
open(out,'wb').write(u.mem_read(B,SZ))
import json;json.dump({hex(k):v for k,v in names.items()},open(out+'.apis.json','w'))
print('time',round(time.time()-t,1),'apis',len(names),'dlls',list(mods))
