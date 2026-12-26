#!/usr/bin/env python3
"""Generate two original, non-game test layers for the dual-screen model bridge."""
import pathlib,sys,struct,zlib
from layercodec import encode_rle
out=pathlib.Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
W,H=400,240
def png_chunk(kind,data):
 return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data)&0xffffffff)
def png_encode(rgba):
 raw=b"".join(b"\0"+rgba[y*W*4:(y+1)*W*4] for y in range(H))
 return b"\x89PNG\r\n\x1a\n"+png_chunk(b"IHDR",struct.pack(">IIBBBBB",W,H,8,6,0,0,0))+png_chunk(b"IDAT",zlib.compress(raw,9))+png_chunk(b"IEND",b"")
def make(fn,shapes):
 data=bytearray(W*H*4)
 for x1,y1,x2,y2,rgba in shapes:
  for y in range(y1,y2):
   at=(y*W+x1)*4;data[at:at+(x2-x1)*4]=bytes(rgba)*(x2-x1)
 (out/fn).write_bytes(data)
 (out/pathlib.Path(fn).with_suffix(".rle")).write_bytes(encode_rle(data))
 (out/pathlib.Path(fn).with_suffix(".png")).write_bytes(png_encode(data))
# Original stylized training robot: body and equipment are separate layers.
make('body.rgba',[(176,42,224,88,(115,167,208,255)),(158,93,242,172,(77,123,166,255)),(143,101,158,164,(98,143,179,255)),(242,101,257,164,(98,143,179,255)),(170,172,192,218,(88,130,164,255)),(208,172,230,218,(88,130,164,255)),(183,57,193,65,(15,30,42,255)),(207,57,217,65,(15,30,42,255))])
make('gear.rgba',[(158,93,242,108,(232,170,72,230)),(179,111,221,145,(233,189,98,220)),(190,122,210,134,(242,245,237,255)),(165,157,235,166,(232,170,72,220))])
