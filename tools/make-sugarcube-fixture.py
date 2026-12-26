#!/usr/bin/env python3
"""Build an original compatibility fixture with the unmodified upstream SugarCube format."""
import argparse, html as htmlutil, json, pathlib, shutil, subprocess, sys, zipfile
p=argparse.ArgumentParser()
p.add_argument("release_zip",type=pathlib.Path)
p.add_argument("output",type=pathlib.Path)
p.add_argument("--many",action="store_true",help="Generate a large metadata catalog")
p.add_argument("--large",action="store_true",help="Add dormant original synthetic passage payloads")
a=p.parse_args()
root=pathlib.Path(__file__).resolve().parent.parent
a.output.mkdir(parents=True,exist_ok=True)
shutil.copytree(root/"webcompat"/"modules",a.output/"modules",dirs_exist_ok=True)
shutil.copyfile(root/"webcompat"/"sugarcube-app.js",a.output/"app.js")
with zipfile.ZipFile(a.release_zip) as z:
 raw=z.read("sugarcube-2/format.js").decode("utf-8")
 fmt=json.loads(raw[raw.index("{"):raw.rindex("}")+1])
 assert fmt["name"]=="SugarCube" and fmt["version"]=="2.36.1"
 (a.output/"modules"/"sugarcube-LICENSE").write_bytes(z.read("sugarcube-2/LICENSE"))
# A standalone, independently authored fixture for engine, controls and native graphics.
passages=[
 ("Start", '<<set $n = 7, $equipped = false>>Ready. [[Continue->Next]] <<link "Load test">><<run Save.slots.load(0)>><</link>>'),
 ("Next", '<<set $n += 3>>Value: <<print $n>> <img data-native-layer src="models/body.png" alt="Robot"> Call sign: <<textbox "$callsign" "Scout">> [[Open model->Model]] <<link "Save test">><<run Save.slots.save(0)>><</link>>'),
 ("Model", 'Call sign: <<print $callsign>> <img data-native-layer src="models/body.png" alt="Robot"> <<if $equipped>><img data-native-layer src="models/gear.png" alt="Equipment"> Equipped.<<else>>Unarmored.<</if>> <<link "Toggle gear">><<set $equipped = !$equipped>><<goto "Model">><</link>> <<link "Save test">><<run Save.slots.save(0)>><</link>>'),
]
if a.large:
 for i in range(96):
  passages.append((f"Dormant-{i:03d}",f"Original synthetic payload {i} " + "unused test data. "*4096))
if a.many:
 for i in range(16981):
  passages.append((f"Independent-{i:05d}",f"Original test {i}. "+("generic payload. "*123)))
story='<tw-storydata name="Passthrough Test" startnode="1" creator="Twine" creator-version="2.3.16" ifid="C4D1D51F-56D4-4DBE-9BB0-EA37C15488A8" format="SugarCube" format-version="2.36.1" options="" hidden><style role="stylesheet" id="twine-user-stylesheet" type="text/twine-css"></style><script role="script" id="twine-user-script" type="text/twine-javascript"></script>'
parts=[story]
for i,(name,body) in enumerate(passages,1):
 parts.append(f'<tw-passagedata pid="{i}" name="{name}" tags="" position="{i*200},100" size="100,100">{htmlutil.escape(body,quote=False)}</tw-passagedata>')
parts.append('</tw-storydata>')
story="".join(parts)
subprocess.run([sys.executable,str(root/"tools"/"demo_model.py"),str(a.output/"models")],check=True)
for layer in (a.output/"models").glob("*.rgba"):layer.unlink()
html=fmt["source"].replace("{{STORY_NAME}}","Passthrough Test").replace("{{STORY_DATA}}",story)
(a.output/"fixtures").mkdir(exist_ok=True)
(a.output/"fixtures"/"sugarcube.html").write_text(html,encoding="utf-8")
print(f"Generated original {len(passages)}-passage dual-screen test using upstream SugarCube",fmt["version"])
