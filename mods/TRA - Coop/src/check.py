import sys,re,capstone
d=open(sys.argv[1],'rb').read();B=0x400000
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
import glob
A={}
for f in glob.glob('/root/work/hook/src/**/*.*',recursive=True):
  for m in re.finditer(r'GET_ADDRESS\((0x\w+), *(0x\w+), *(0x\w+)\)',open(f,errors='replace').read()):
    a=int(m[2],16)
    if a:A.setdefault(a,f.split('src/')[1])
import collections,math
for s in range(0,0x85a000,0x40000):
  b=d[0x1000+s:0x1000+s+0x40000];c=collections.Counter(b);print(hex(B+0x1000+s),round(-sum(v/len(b)*math.log2(v/len(b)) for v in c.values()),2),end=' | ')
print()
for a in sorted(A):
  if a<0x700000:
    ins=[f'{i.mnemonic} {i.op_str}' for i in md.disasm(d[a-B:a-B+16],a)][:4]
    print(hex(a),A[a],'prev',d[a-B-2:a-B].hex(),ins)
