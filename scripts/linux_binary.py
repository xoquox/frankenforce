"""Read and validate the release ELF without depending on a host linker tool."""
import re
import struct
from pathlib import Path

def inspect(path, library=False):
    raw=Path(path).read_bytes()
    if raw[:6]!=b'\x7fELF\x02\x01' or struct.unpack_from('<H',raw,18)[0]!=62:
        raise ValueError('Expected a little-endian x86-64 ELF: '+str(path))
    phoff=struct.unpack_from('<Q',raw,32)[0];size,count=struct.unpack_from('<HH',raw,54)
    segments=[struct.unpack_from('<IIQQQQQQ',raw,phoff+i*size) for i in range(count)]
    interpreter='';tags={};needed=[]
    for kind,flags,offset,address,physical,length,memory,alignment in segments:
        if kind==3:interpreter=raw[offset:offset+length].rstrip(b'\0').decode()
        if kind==2:
            for at in range(offset,offset+length,16):
                tag,value=struct.unpack_from('<qQ',raw,at)
                if tag==0:break
                if tag==1:needed.append(value)
                else:tags[tag]=value
    table=None
    if 5 in tags:
        for kind,flags,offset,address,physical,length,memory,alignment in segments:
            if kind==1 and address<=tags[5]<address+length:table=offset+tags[5]-address;break
    if table is None:raise ValueError('ELF dynamic string table missing: '+str(path))
    def string(index):
        start=table+index;return raw[start:raw.index(b'\0',start)].decode()
    dependencies=[string(index) for index in needed]
    rpaths=[string(tags[tag]) for tag in (15,29) if tag in tags]
    if not library and interpreter!='/lib64/ld-linux-x86-64.so.2':
        raise ValueError('Release needs the standard Linux ELF interpreter: '+interpreter)
    if library and interpreter:raise ValueError('Unexpected interpreter on shared library')
    if any(value!='$ORIGIN/lib' for value in rpaths):raise ValueError('Non-relocatable runtime path: '+str(rpaths))
    if not library and rpaths!=['$ORIGIN/lib']:raise ValueError('Bundled library search path missing')
    if any('/' in name for name in dependencies):raise ValueError('Absolute library dependency: '+str(dependencies))
    if re.search(rb'/[a-z]+/store/[a-z0-9]{32}-',raw):raise ValueError('Distribution-specific store path in release ELF')
    versions=[tuple(map(int,m.groups(default=b'0'))) for m in re.finditer(rb'GLIBC_(\d+)\.(\d+)(?:\.(\d+))?',raw)]
    maximum=max(versions,default=(0,0,0))
    if maximum>(2,12,0):raise ValueError('Release exceeds its glibc 2.12 baseline: '+str(maximum))
    return {'interpreter':interpreter,'needed':dependencies,'runtime_paths':rpaths,'glibc_max':'.'.join(map(str,maximum))}
