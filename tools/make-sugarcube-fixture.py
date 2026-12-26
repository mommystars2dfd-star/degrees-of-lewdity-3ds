#!/usr/bin/env python3
"""Build an original compatibility fixture with the unmodified upstream SugarCube format."""
import argparse, json, pathlib, shutil, zipfile
p=argparse.ArgumentParser()
p.add_argument("release_zip",type=pathlib.Path)
p.add_argument("output",type=pathlib.Path)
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
# This standalone page is only an original test of standard engine macros.
story='''<tw-storydata name="Passthrough Test" startnode="1" creator="Twine" creator-version="2.3.16" ifid="C4D1D51F-56D4-4DBE-9BB0-EA37C15488A8" format="SugarCube" format-version="2.36.1" options="" hidden>
<style role="stylesheet" id="twine-user-stylesheet" type="text/twine-css"></style>
<script role="script" id="twine-user-script" type="text/twine-javascript"></script>
<tw-passagedata pid="1" name="Start" tags="" position="100,100" size="100,100">&lt;&lt;set $n = 7&gt;&gt;Ready. [[Continue-&gt;Next]] &lt;&lt;link "Load test"&gt;&gt;&lt;&lt;run Save.slots.load(0)&gt;&gt;&lt;&lt;/link&gt;&gt;</tw-passagedata>
<tw-passagedata pid="2" name="Next" tags="" position="300,100" size="100,100">&lt;&lt;set $n += 3&gt;&gt;Value: &lt;&lt;print $n&gt;&gt; &lt;&lt;link "Save test"&gt;&gt;&lt;&lt;run Save.slots.save(0)&gt;&gt;&lt;&lt;/link&gt;&gt;</tw-passagedata>
</tw-storydata>'''
html=fmt["source"].replace("{{STORY_NAME}}","Passthrough Test").replace("{{STORY_DATA}}",story)
(a.output/"fixtures").mkdir(exist_ok=True)
(a.output/"fixtures"/"sugarcube.html").write_text(html,encoding="utf-8")
print("Generated original 2-passage test using upstream SugarCube",fmt["version"])
