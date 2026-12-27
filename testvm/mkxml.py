# rewrites win11-gputest.xml for the shared GPU. argv[1]: spicegl | headless
import os,sys,xml.etree.ElementTree as E
P=os.path.dirname(os.path.dirname(os.path.realpath(__file__))); T=P+'/testvm'; Q='http://libvirt.org/schemas/domain/qemu/1.0'; E.register_namespace('qemu',Q)
r=E.parse(T+'/win11-gputest.xml').getroot(); d=r.find('devices')
assert not d.findall('hostdev')
d.find('emulator').text=T+'/qemu-boxed'
for t in ('memoryBacking','{%s}override'%Q,'{%s}commandline'%Q):
    for x in r.findall(t): r.remove(x)
mb=E.Element('memoryBacking'); E.SubElement(mb,'source',type='memfd'); E.SubElement(mb,'access',mode='shared')
r.insert(list(r).index(r.find('currentMemory'))+1,mb)
for t in ('graphics','video'):
    for x in d.findall(t): d.remove(x)
g=E.SubElement(d,'graphics',type='spice')
if sys.argv[1]=='spicegl':
    E.SubElement(g,'listen',type='none'); E.SubElement(g,'image',compression='off'); E.SubElement(g,'streaming',mode='off'); E.SubElement(g,'gl',enable='yes',rendernode='/dev/dri/renderD128')
else:
    g.set('autoport','yes'); g.set('listen','127.0.0.1'); h=E.SubElement(d,'graphics',type='egl-headless'); E.SubElement(h,'gl',rendernode='/dev/dri/renderD128')
v=E.SubElement(d,'video'); m=E.SubElement(v,'model',type='virtio',heads='1',primary='yes',blob='on'); E.SubElement(m,'acceleration',accel3d='yes')
if not any(x.get('device')=='cdrom' for x in d.findall('disk')):
    c=E.SubElement(d,'disk',type='file',device='cdrom'); E.SubElement(c,'driver',name='qemu',type='raw'); E.SubElement(c,'source',file=T+'/venera.iso'); E.SubElement(c,'target',dev='sdb',bus='sata'); E.SubElement(c,'readonly')
if not any(c.find('target').get('name')=='org.qemu.guest_agent.0' for c in d.findall('channel')):
    c=E.SubElement(d,'channel',type='unix'); E.SubElement(c,'target',type='virtio',name='org.qemu.guest_agent.0')
f=E.SubElement(E.SubElement(E.SubElement(r,'{%s}override'%Q),'{%s}device'%Q,alias='video0'),'{%s}frontend'%Q)
E.SubElement(f,'{%s}property'%Q,name='venus',type='bool',value='true'); E.SubElement(f,'{%s}property'%Q,name='hostmem',type='unsigned',value='4294967296')
E.ElementTree(r).write(T+'/win11-gputest.xml')
