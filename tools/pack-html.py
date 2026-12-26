#!/usr/bin/env python3
"""Pack an independently authored self-contained SugarCube export with lazy passage payloads."""
import argparse, html, pathlib, shutil, tempfile
from html.parser import HTMLParser
from pack import make_pack
from layercodec import validate_rle
LIMIT=2*1024*1024
MAX_SOURCE=128*1024*1024
LAYER_SIZE=400*240*4
class Inspect(HTMLParser):
    def __init__(self,source):
        super().__init__(convert_charrefs=False)
        self.source=source;self.lines=[0]
        self.lines.extend(i+1 for i,ch in enumerate(source) if ch=="\n")
        self.story=False;self.in_story=False;self.external=[];self.passages=[];self.current=None
    def pos(self):
        line,col=self.getpos();return self.lines[line-1]+col
    def handle_starttag(self,tag,attrs):
        attrs=dict(attrs)
        if self.current is not None:raise ValueError("Expected escaped text inside tw-passagedata")
        if tag=="tw-storydata":
            if self.story or self.in_story:raise ValueError("Multiple story containers")
            self.story=attrs.get("format","").lower()=="sugarcube";self.in_story=True
        if tag=="script" and attrs.get("src"):self.external.append(attrs["src"])
        if tag=="tw-passagedata" and self.in_story:
            if "data-t3-resource" in attrs:raise ValueError("Input already contains lazy passage markers")
            start=self.pos();end=start+len(self.get_starttag_text())
            self.current=(start,end)
    def handle_endtag(self,tag):
        if self.current is not None:
            if tag!="tw-passagedata":raise ValueError("Unexpected markup inside passage")
            start,end=self.current;stop=self.pos()
            close=self.source.find(">",stop)+1
            if close<=stop:raise ValueError("Invalid closing passage tag")
            self.passages.append((start,end,stop,close));self.current=None
        if tag=="tw-storydata":self.in_story=False
    def handle_comment(self,data):
        if self.current is not None:raise ValueError("Unexpected raw comment in passage")
    def handle_startendtag(self,tag,attrs):
        if self.current is not None or tag=="tw-passagedata":raise ValueError("Unexpected self-closing passage markup")
def split_passages(text,stage):
    check=Inspect(text);check.feed(text);check.close()
    if not check.story or check.current or check.in_story:raise ValueError("Expected a complete SugarCube Twine HTML export")
    if check.external:raise ValueError("External script references are not supported yet")
    if not check.passages:raise ValueError("No passages found")
    payloads=stage/"passages";payloads.mkdir()
    parts=[];last=0;total=0
    for i,(start,end,stop,close) in enumerate(check.passages):
        key=f"passages/{i:06d}.txt"
        value=html.unescape(text[end:stop]).encode("utf-8")
        if len(value)>LIMIT:raise ValueError(f"Passage {i+1} exceeds the 2 MiB per-resource limit")
        (stage/key).write_bytes(value);total+=len(value)
        parts.extend((text[last:end-1],f' data-t3-resource="{key}">',text[stop:close]))
        last=close
    parts.append(text[last:])
    shell="".join(parts).encode("utf-8")
    if len(shell)>LIMIT:raise ValueError("HTML engine/scripts/metadata exceed 2 MiB even after splitting passages")
    print(f"Externalized {len(check.passages):,} passages ({total:,} bytes); startup HTML {len(shell):,} bytes")
    return shell
def package(page,output,layers,license_path=None):
    root=pathlib.Path(__file__).resolve().parent.parent
    if page.stat().st_size>MAX_SOURCE:raise ValueError("Input exceeds the 128 MiB desktop compiler limit")
    with page.open(encoding="utf-8",newline="") as f:text=f.read()
    if not (root/"webcompat/modules/linkedom.mjs").is_file():raise ValueError("Run tools/fetch-webcompat.sh first")
    with tempfile.TemporaryDirectory() as temp:
        stage=pathlib.Path(temp)
        shutil.copytree(root/"webcompat/modules",stage/"modules")
        if license_path:shutil.copy2(license_path,stage/"modules"/"sugarcube-LICENSE")
        shutil.copy2(root/"webcompat/sugarcube-app.js",stage/"app.js")
        (stage/"fixtures").mkdir()
        (stage/"fixtures/sugarcube.html").write_bytes(split_passages(text,stage))
        if layers:
            (stage/"models").mkdir()
            for path in sorted(list(layers.glob("*.rgba"))+list(layers.glob("*.rle"))):
                if path.is_symlink() or not path.is_file():raise ValueError(f"Invalid layer: {path.name}")
                if path.suffix==".rgba" and path.stat().st_size!=LAYER_SIZE:raise ValueError(f"Invalid RGBA layer: {path.name}")
                if path.suffix==".rle" and (path.stat().st_size>576004 or not validate_rle(path.read_bytes())):raise ValueError(f"Invalid RLE layer: {path.name}")
                shutil.copy2(path,stage/"models"/path.name)
        make_pack(stage,output)
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("html",type=pathlib.Path);parser.add_argument("output",type=pathlib.Path)
    parser.add_argument("--layers",type=pathlib.Path,help="Optional directory of preconverted 400x240 RGBA layers")
    parser.add_argument("--engine-license",type=pathlib.Path,help="Optional license accompanying the HTML engine")
    args=parser.parse_args()
    try:package(args.html,args.output,args.layers,args.engine_license)
    except (ValueError,OSError) as exc:parser.exit(1,f"Cannot package: {exc}\n")
