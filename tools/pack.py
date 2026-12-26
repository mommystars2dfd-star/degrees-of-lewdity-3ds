#!/usr/bin/env python3
"""Generic seekable resource pack; stream local directory and optional ZIP entries."""
import argparse, pathlib, struct, os, tempfile, zipfile, stat
from contextlib import ExitStack
MAGIC=b'T3PACK01'
ENTRY=struct.Struct('<256sII')
HEADER=struct.Struct('<8sI')
MAX_FILE=0x7fffffff
ASSET_EXTENSIONS={".png",".js",".css",".gif",".jpg",".jpeg",".webp",".woff",".woff2",".ttf",".json"}
def checked_key(name):
    key=name.encode("utf-8")
    if not key or len(key)>255 or b"\0" in key or "\\" in name or ":" in name or name.startswith("/") or any(p in ("",".","..") for p in name.split("/")):
        raise ValueError(f"unsupported resource name: {name}")
    return key
def make_pack(folder, output, archive=None, prefix=""):
    folder=pathlib.Path(folder).resolve();output=pathlib.Path(output).resolve()
    if not folder.is_dir() or output.is_relative_to(folder):raise ValueError("input must be a directory and output must be outside it")
    if archive and output==pathlib.Path(archive).resolve():raise ValueError("output must differ from source archive")
    prefix=prefix.strip("/")
    if prefix:checked_key(prefix);prefix+="/"
    with ExitStack() as stack:
        z=stack.enter_context(zipfile.ZipFile(archive)) if archive else None
        entries=[]
        for p in folder.rglob("*"):
            if not p.is_file():continue
            if p.is_symlink():raise ValueError(f"symlink refused: {p}")
            entries.append((checked_key(p.relative_to(folder).as_posix()),p,p.stat().st_size,False))
        if z:
            for item in z.infolist():
                if item.is_dir() or not item.filename.startswith(prefix):continue
                name=item.filename[len(prefix):]
                if pathlib.PurePosixPath(name).suffix.lower() not in ASSET_EXTENSIONS:continue
                if stat.S_ISLNK(item.external_attr>>16):raise ValueError("archive symlink refused")
                key=checked_key(name)
                if key in (b"app.js",) or key.startswith((b"modules/",b"fixtures/",b"passages/")):raise ValueError("archive asset collides with runtime namespace")
                entries.append((key,item,item.file_size,True))
        entries.sort(key=lambda e:e[0])
        if any(a[0]==b[0] for a,b in zip(entries,entries[1:])):raise ValueError("duplicate resource path")
        offset=HEADER.size+ENTRY.size*len(entries)
        if offset+sum(e[2] for e in entries)>MAX_FILE:raise ValueError("pack exceeds 2 GiB")
        output.parent.mkdir(parents=True,exist_ok=True);temp=None
        try:
            with tempfile.NamedTemporaryFile(dir=output.parent,delete=False) as f:
                temp=pathlib.Path(f.name);f.write(HEADER.pack(MAGIC,len(entries)))
                for key,p,n,archived in entries:
                    f.write(ENTRY.pack(key,offset,n));offset+=n
                for key,p,n,archived in entries:
                    with (z.open(p) if archived else p.open("rb")) as r:
                        written=0
                        while chunk:=r.read(65536):
                            f.write(chunk);written+=len(chunk)
                            if written>n:raise ValueError("resource exceeds declared size")
                        if written!=n:raise ValueError("resource size changed")
            os.replace(temp,output)
        finally:
            if temp and temp.exists():temp.unlink()
    print(f"Packed {len(entries)} resources; {output.stat().st_size:,} bytes")
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("folder");p.add_argument("output")
    p.add_argument("--assets-zip");p.add_argument("--asset-prefix",default="")
    a=p.parse_args();make_pack(a.folder,a.output,a.assets_zip,a.asset_prefix)
