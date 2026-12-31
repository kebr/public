import sys,capstone,struct
d=open('/root/work/out/tra.bin','rb').read();B=0x400000
md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
mode,a=sys.argv[1],int(sys.argv[2],16)
if mode=='d':
  n=int(sys.argv[3])
  for i in list(md.disasm(d[a-B:a-B+n],a)):print(hex(i.address),i.mnemonic,i.op_str)
else:
  r=[]
  for o in range(0x1000,0x261000):
    if d[o] in(0xe8,0xe9) and (o+5+struct.unpack_from('<i',d,o+1)[0]+B)==a:r.append(hex(B+o))
  p=struct.pack('<I',a);o=d.find(p,0x1000)
  dr=[]
  while o!=-1 and o<0x6c0000:dr.append(hex(B+o));o=d.find(p,o+1)
  print(hex(a),'calls',len(r),r[:40],'refs',len(dr),dr[:60])
