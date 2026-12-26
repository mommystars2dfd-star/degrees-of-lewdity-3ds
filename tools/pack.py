#!/usr/bin/env python3
"""Generic seekable resource pack: header, sorted fixed-size index, payloads."""
import argparse, pathlib, struct, os, tempfile
MAGIC=b'T3PACK01'
ENTRY=struct.Struct('<256sII')
HEADER=struct.Struct('<8sI')
MAX_FILE=0x7fffffff
def make_pack(folder, output):
    folder=pathlib.Path(folder).resolve()
    output=pathlib.Path(output).resolve()
    if not folder.is_dir() or output.is_relative_to(folder):
        raise ValueError('input must be a directory and output must be outside it')
    entries=[]
    for p in folder.rglob('*'):
        if not p.is_file(): continue
        if p.is_symlink(): raise ValueError(f'symlink refused: {p}')
        key=p.relative_to(folder).as_posix().encode('utf-8')
        if len(key)>255 or b'\0' in key: raise ValueError(f'unsupported resource name: {p}')
        entries.append((key,p,p.stat().st_size))
    entries.sort()
    offset=HEADER.size+ENTRY.size*len(entries)
    if offset+sum(e[2] for e in entries)>MAX_FILE: raise ValueError('pack exceeds 2 GiB')
    output.parent.mkdir(parents=True,exist_ok=True)
    temp=None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent,delete=False) as f:
            temp=pathlib.Path(f.name)
            f.write(HEADER.pack(MAGIC,len(entries)))
            for key,p,n in entries:
                f.write(ENTRY.pack(key,offset,n));offset+=n
            for key,p,n in entries:
                with p.open('rb') as r:
                    written=0
                    while chunk:=r.read(65536):
                        f.write(chunk);written+=len(chunk)
                    if written!=n: raise ValueError(f'file changed: {p}')
        os.replace(temp,output)
    finally:
        if temp and temp.exists(): temp.unlink()
    print(f'Packed {len(entries)} resources; {output.stat().st_size:,} bytes')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('folder');p.add_argument('output')
    a=p.parse_args();make_pack(a.folder,a.output)
