#!/usr/bin/env python3
"""Convert an independently supplied image into a transparent 400x240 native RGBA layer."""
import argparse, pathlib
from PIL import Image,ImageOps
from layercodec import encode_rle
p=argparse.ArgumentParser(description=__doc__)
p.add_argument("input",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
a=p.parse_args()
if a.input.resolve()==a.output.resolve():p.error("Input and output must differ")
with Image.open(a.input) as im:
    layer=ImageOps.contain(im.convert("RGBA"),(400,240),Image.Resampling.LANCZOS)
canvas=Image.new("RGBA",(400,240),(0,0,0,0))
canvas.paste(layer,((400-layer.width)//2,(240-layer.height)//2))
raw=canvas.tobytes()
if a.output.suffix==".rle":a.output.write_bytes(encode_rle(raw))
elif a.output.suffix==".rgba":a.output.write_bytes(raw)
else:p.error("Output extension must be .rgba or .rle")
