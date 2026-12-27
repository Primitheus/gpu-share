#!/usr/bin/env python3
"""patch-refresh.py <viogpu3d.sys from Venera 0.2.5.193> <out> <hz>
Changes the refresh rate compiled into the driver (kVsyncPeriod100ns and BuildVideoSignalInfo in viogpu_vidpn.cpp).
Removes the signature and updates the checksum: the result has to be signed again."""
import sys,struct,hashlib
src,out,hz=sys.argv[1],sys.argv[2],int(sys.argv[3]); b=bytearray(open(src,'rb').read())
assert hashlib.sha256(b).hexdigest()=='a950695155b9905c67e7be2a98666398a429fdcf1666aecf085013ba4d9ae92c','not the driver this was written for'
pe=struct.unpack_from('<I',b,0x3c)[0]; nsec,optsz=struct.unpack_from('<H',b,pe+6)[0],struct.unpack_from('<H',b,pe+20)[0]; opt=pe+24
base=struct.unpack_from('<Q',b,opt+24)[0]
secs=[struct.unpack_from('<4I',b,opt+optsz+40*i+8) for i in range(nsec)]
def off(va):
    r=va-base
    for vs,a,rs,ro in secs:
        if a<=r<a+rs: return r-a+ro
    raise SystemExit('bad address')
OLD,LEAD=166666,333333; NEW=10_000_000//hz; CLK=148500000
assert 60<hz<=240 and CLK*hz//60<2**31
den=CLK//hz; assert den*hz==CLK,'rate does not divide evenly'
i32=lambda v:struct.pack('<i',v); u32=lambda v:struct.pack('<I',v)
# (instruction address, its length, old bytes of the constant, new bytes)
for va,n,o,w in [(0x14000a380,7,i32(OLD),i32(NEW)),(0x14000a38c,7,i32(OLD),i32(NEW)),(0x14000a3a6,7,i32(OLD),i32(NEW)),
    (0x14000a39f,7,i32(LEAD-OLD),i32(LEAD-NEW)),(0x14000a408,5,i32(OLD),i32(NEW)),(0x14000a4ca,6,i32(OLD),i32(NEW)),
    (0x14000a502,7,i32(-OLD),i32(-NEW)),(0x140023b7a,10,u32(CLK)+u32(CLK//60),u32(CLK)+u32(den)),
    (0x14002b231,8,i32(CLK),i32(CLK*hz//60)),
    (0x14000f810,16,struct.pack('<4I',CLK,CLK//60,67500,1),struct.pack('<4I',CLK,den,67500*hz//60,1))]:
    p=off(va)+n-len(o); assert b[p:p+len(o)]==o,hex(va); b[p:p+len(o)]=w
sec=opt+112+8*4; so,ss=struct.unpack_from('<2I',b,sec)
if so: assert so+ss==len(b); del b[so:]; struct.pack_into('<2I',b,sec,0,0)
def checksum(b):
    c=bytearray(b); struct.pack_into('<I',c,opt+64,0); c+=b'\0'*(len(c)%2); s=sum(struct.unpack('<%dH'%(len(c)//2),c))
    while s>>16: s=(s&0xffff)+(s>>16)
    return s+len(b)
struct.pack_into('<I',b,opt+64,checksum(b)); open(out,'wb').write(b); print('ok:',hz,'Hz, period',NEW,'x100ns')
