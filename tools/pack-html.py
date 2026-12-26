#!/usr/bin/env python3
"""Package a local, independently authored, self-contained SugarCube HTML document."""
import argparse, pathlib, shutil, tempfile
from html.parser import HTMLParser
from pack import make_pack
LIMIT=2*1024*1024
LAYER_SIZE=400*240*4
class Inspect(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.story=False
        self.external=[]
    def handle_starttag(self, tag, attrs):
        attrs=dict(attrs)
        if tag=="tw-storydata":
            self.story=attrs.get("format","").lower()=="sugarcube"
        if tag=="script" and attrs.get("src"):
            self.external.append(attrs["src"])
def package(page, output, layers):
    root=pathlib.Path(__file__).resolve().parent.parent
    if page.stat().st_size>LIMIT:
        raise ValueError("HTML exceeds the current runtime's 2 MiB input limit")
    text=page.read_text(encoding="utf-8")
    check=Inspect();check.feed(text);check.close()
    if not check.story:raise ValueError("Expected a self-contained SugarCube Twine HTML export")
    if check.external:raise ValueError("External script references are not supported yet")
    if not (root/"webcompat/modules/linkedom.mjs").is_file():
        raise ValueError("Run tools/fetch-webcompat.sh first")
    with tempfile.TemporaryDirectory() as temp:
        stage=pathlib.Path(temp)
        shutil.copytree(root/"webcompat/modules",stage/"modules")
        shutil.copy2(root/"webcompat/sugarcube-app.js",stage/"app.js")
        (stage/"fixtures").mkdir()
        shutil.copy2(page,stage/"fixtures/sugarcube.html")
        if layers:
            (stage/"models").mkdir()
            for path in sorted(layers.glob("*.rgba")):
                if path.is_symlink() or not path.is_file() or path.stat().st_size!=LAYER_SIZE:
                    raise ValueError(f"Invalid 400x240 RGBA layer: {path.name}")
                shutil.copy2(path,stage/"models"/path.name)
        make_pack(stage,output)
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("html",type=pathlib.Path)
    parser.add_argument("output",type=pathlib.Path)
    parser.add_argument("--layers",type=pathlib.Path,help="Optional directory of preconverted 400x240 RGBA layers")
    args=parser.parse_args()
    try:package(args.html,args.output,args.layers)
    except (ValueError,OSError) as exc:parser.exit(1,f"Cannot package: {exc}\n")
