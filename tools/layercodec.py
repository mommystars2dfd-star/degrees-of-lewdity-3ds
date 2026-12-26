"""RLE1: lossless straight-RGBA run encoding for 400x240 layers."""
import struct
PIXELS=400*240
def encode_rle(raw):
    if len(raw)!=PIXELS*4:raise ValueError("Incorrect RGBA layer dimensions")
    out=bytearray(b"RLE1");last=bytes(raw[:4]);count=0
    for at in range(0,len(raw),4):
        pixel=bytes(raw[at:at+4])
        if pixel!=last or count==65535:
            out+=struct.pack("<H",count)+last;last=pixel;count=0
        count+=1
    out+=struct.pack("<H",count)+last
    return out
def validate_rle(data):
    if len(data)<10 or len(data)>4+PIXELS*6 or data[:4]!=b"RLE1" or (len(data)-4)%6:return False
    counts=[struct.unpack_from("<H",data,i)[0] for i in range(4,len(data),6)]
    return all(counts) and sum(counts)==PIXELS
