#!/usr/bin/env python3
"""Sanity checks for our own unencrypted homebrew CIA's NCCH exheader."""
import pathlib, struct, sys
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
print(f'CIA verified: exheader priority 0x{priority:X}; stack {u32(e+0x1c):,} bytes; RomFS present')
