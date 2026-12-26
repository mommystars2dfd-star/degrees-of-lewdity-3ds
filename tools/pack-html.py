#!/usr/bin/env python3
"""Pack an independently authored self-contained SugarCube export with lazy passage payloads."""
import argparse, html, json, pathlib, shutil, tempfile
from html.parser import HTMLParser
from pack import make_pack
from layercodec import validate_rle
LIMIT=2*1024*1024
SCRIPT_LIMIT=8*1024*1024
MAX_SOURCE=128*1024*1024
LAYER_SIZE=400*240*4
class Inspect(HTMLParser):
    def __init__(self,source):
        super().__init__(convert_charrefs=False)
        self.source=source;self.lines=[0]
        self.lines.extend(i+1 for i,ch in enumerate(source) if ch=="\n")
        self.story=False;self.in_story=False;self.startnode="";self.format_version="";self.external=[];self.passages=[];self.current=None;self.blocks=[];self.block=None
    def pos(self):
        line,col=self.getpos();return self.lines[line-1]+col
    def handle_starttag(self,tag,attrs):
        attrs=dict(attrs)
        if self.current is not None:raise ValueError("Expected escaped text inside tw-passagedata")
        if tag=="tw-storydata":
            if self.story or self.in_story:raise ValueError("Multiple story containers")
            self.story=attrs.get("format","").lower()=="sugarcube";self.in_story=True;self.startnode=attrs.get("startnode","");self.format_version=attrs.get("format-version","")
        if tag=="script" and attrs.get("src"):self.external.append(attrs["src"])
        if self.in_story and tag in ("script","style"):
            start=self.pos();self.block=(tag,start,start+len(self.get_starttag_text()))
        if tag=="tw-passagedata" and self.in_story:
            if "data-t3-resource" in attrs:raise ValueError("Input already contains lazy passage markers")
            start=self.pos();end=start+len(self.get_starttag_text())
            self.current=(start,end,attrs)
    def handle_endtag(self,tag):
        if self.block and self.block[0]==tag:
            kind,start,end=self.block;stop=self.pos();close=self.source.find(">",stop)+1
            self.blocks.append((start,end,stop,close,kind));self.block=None
        if self.current is not None:
            if tag!="tw-passagedata":raise ValueError("Unexpected markup inside passage")
            start,end,attrs=self.current;stop=self.pos()
            close=self.source.find(">",stop)+1
            if close<=stop:raise ValueError("Invalid closing passage tag")
            self.passages.append((start,end,stop,close,attrs));self.current=None
        if tag=="tw-storydata":self.in_story=False
    def handle_comment(self,data):
        if self.current is not None:raise ValueError("Unexpected raw comment in passage")
    def handle_startendtag(self,tag,attrs):
        if self.current is not None or tag=="tw-passagedata":raise ValueError("Unexpected self-closing passage markup")
def split_passages(text,stage,allow_external=False):
    check=Inspect(text);check.feed(text);check.close()
    if not check.story or check.current or check.in_story:raise ValueError("Expected a complete SugarCube Twine HTML export")
    if check.external and not allow_external:raise ValueError("External scripts require a local assets ZIP")
    for ref in check.external:
        key=ref.removeprefix("./")
        if not key or key.startswith("/") or ":" in key or "\\" in key or any(x in ("",".","..") for x in key.split("/")) or not key.endswith(".js"):raise ValueError("External script must be a local relative .js resource")
    if not check.passages:raise ValueError("No passages found")
    payloads=stage/"passages";payloads.mkdir()
    parts=[];last=0;total=0;catalog=[];replacements=[]
    compact=len(check.passages)>1000 and check.format_version=="2.36.1"
    for i,(start,end,stop,close,attrs) in enumerate(check.passages):
        key=f"passages/{i:06d}.txt"
        value=html.unescape(text[end:stop]).encode("utf-8")
        if len(value)>LIMIT:raise ValueError(f"Passage {i+1} exceeds the 2 MiB per-resource limit")
        (stage/key).write_bytes(value);total+=len(value)
        tags=(attrs.get("tags") or "").split()
        regular=not any(t in tags for t in ("init","widget","Twine.private","annotation"))
        is_start=attrs.get("pid")==check.startnode
        if compact and regular:
            if not attrs.get("name"):raise ValueError("Missing passage name")
            catalog.append([attrs["name"],attrs.get("tags") or "",i,attrs.get("pid") or ""])
        if compact and regular and not is_start:
            replacements.append((start,close,""))
        else:
            replacements.append((start,close,text[start:end-1]+f' data-t3-resource="{key}">'+text[stop:close]))
    for i,(start,end,stop,close,kind) in enumerate(check.blocks):
        content=text[end:stop].encode("utf-8")
        if len(content)>(SCRIPT_LIMIT if kind=="script" else LIMIT):raise ValueError(f"Story {kind} block exceeds native resource limit")
        if not content:continue
        key=f"fixtures/story-{kind}-{i:06d}.txt"
        (stage/key).write_bytes(content)
        replacements.append((start,close,text[start:end-1]+f' data-t3-{kind}="{key}">'+text[stop:close]))
    for start,close,replacement in sorted(replacements):
        if start<last:raise ValueError("Overlapping story data")
        parts.extend((text[last:start],replacement));last=close
    parts.append(text[last:])
    if compact:
        raw=json.dumps(catalog,ensure_ascii=False,separators=(",",":")).encode("utf-8")
        if len(raw)>LIMIT:raise ValueError("Compact passage catalog exceeds 2 MiB")
        (stage/"fixtures"/"passage-catalog.json").write_bytes(raw)
        print(f"Compact catalog: {len(catalog):,} regular entries; {len(raw):,} bytes")
    shell="".join(parts).encode("utf-8")
    if len(shell)>LIMIT:raise ValueError("HTML engine/scripts/metadata exceed 2 MiB even after splitting passages")
    print(f"Externalized {len(check.passages):,} passages ({total:,} bytes); startup HTML {len(shell):,} bytes")
    return shell
def package(page,output,layers,license_path=None,archive=None,prefix=""):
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
        (stage/"fixtures/sugarcube.html").write_bytes(split_passages(text,stage,bool(archive)))
        if layers:
            (stage/"models").mkdir()
            for path in sorted(list(layers.glob("*.rgba"))+list(layers.glob("*.rle"))+list(layers.glob("*.png"))):
                if path.is_symlink() or not path.is_file():raise ValueError(f"Invalid layer: {path.name}")
                if path.suffix==".rgba" and path.stat().st_size!=LAYER_SIZE:raise ValueError(f"Invalid RGBA layer: {path.name}")
                if path.suffix==".rle" and (path.stat().st_size>576004 or not validate_rle(path.read_bytes())):raise ValueError(f"Invalid RLE layer: {path.name}")
                if path.suffix==".png" and path.stat().st_size>LIMIT:raise ValueError(f"PNG layer exceeds the native input limit: {path.name}")
                shutil.copy2(path,stage/"models"/path.name)
        make_pack(stage,output,archive,prefix)
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("html",type=pathlib.Path);parser.add_argument("output",type=pathlib.Path)
    parser.add_argument("--layers",type=pathlib.Path,help="Optional directory of preconverted 400x240 RGBA layers")
    parser.add_argument("--engine-license",type=pathlib.Path,help="Optional license accompanying the HTML engine")
    parser.add_argument("--assets-zip",type=pathlib.Path,help="Optional ZIP of local web assets; streamed without extracting")
    parser.add_argument("--asset-prefix",default="",help="ZIP directory corresponding to the HTML document root")
    args=parser.parse_args()
    try:package(args.html,args.output,args.layers,args.engine_license,args.assets_zip,args.asset_prefix)
    except (ValueError,OSError) as exc:parser.exit(1,f"Cannot package: {exc}\n")
