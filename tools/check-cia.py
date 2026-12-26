#!/usr/bin/env python3
"""Sanity checks for our own unencrypted homebrew CIA's NCCH exheader."""
import hashlib, pathlib, struct, sys
b=pathlib.Path(sys.argv[1]).read_bytes()
u32=lambda pos:struct.unpack_from('<I',b,pos)[0]
# NCCH magic sits 0x100 bytes into its header; only accept the expected
# application and unencrypted exheader. Reject invalid app priority.
hits=[]
pos=0
while True:
 magic=b.find(b'NCCH',pos)
 if magic<0:break
 i=magic-0x100;pos=magic+4;e=i+0x200
 if i>=0 and e+0x400<=len(b) and b[e:e+8]==b'Twine3DS': hits.append((i,e))
assert len(hits)==1, f'expected one Twine3DS NCCH, found {len(hits)}'
i,e=hits[0]
priority=b[e+0x20f]
assert 0x18<=priority<=0x3f, f'invalid app main-thread priority: {priority}'
assert priority==0x30,f'unexpected main-thread priority: {priority}'
assert u32(e+0x1c)>=0x80000,'stack smaller than runtime request'
assert u32(i+0x1b4)>0,'missing RomFS'
assert b[e+0xd]&2,'exheader does not permit SD application installation'
unit=0x200 << b[i+0x18e]
def check_region(label,offset_field,size_field,hash_field,hash_size_field=None):
 offset=u32(i+offset_field)*unit
 size=u32(i+size_field)*unit
 assert offset and size and i+offset+size<=len(b),f'missing or invalid {label} region'
 hash_size=u32(i+hash_size_field)*unit if hash_size_field is not None else size
 assert 0<hash_size<=size,f'invalid {label} hash length'
 assert hashlib.sha256(b[i+offset:i+offset+hash_size]).digest()==b[i+hash_field:i+hash_field+32],f'{label} SHA-256 mismatch'
 return size
logo_size=check_region('boot logo',0x198,0x19c,0x130)
check_region('ExeFS',0x1a0,0x1a4,0x1c0,0x1a8)
check_region('RomFS',0x1b0,0x1b4,0x1e0,0x1b8)
assert hashlib.sha256(b[e:e+0x400]).digest()==b[i+0x160:i+0x180],'exheader SHA-256 mismatch'
print(f'CIA verified: exheader priority 0x{priority:X}; stack {u32(e+0x1c):,} bytes; boot logo {logo_size:,} bytes; ExeFS/RomFS/exheader SHA-256 valid')
