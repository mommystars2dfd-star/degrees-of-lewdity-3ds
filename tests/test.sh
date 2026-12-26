#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tools/fetch-png-decoder.sh
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
python3 - "$tmp" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1])/'resources';(p/'passages').mkdir(parents=True)
for i in range(17000): (p/'passages'/f'p{i:05}.txt').write_text(f'entry {i}')
(p/'empty.txt').touch()
(p/'large.bin').write_bytes(b'x'*1024*1024)
PY
python3 tools/pack.py "$tmp/resources" "$tmp/story.pack"
cc -std=c11 -Wall -Wextra -Werror -O2 -Isource source/pack.c tests/pack_test.c -o "$tmp/test"
"$tmp/test" "$tmp/story.pack"
python3 - "$tmp" <<'PY'
import pathlib,struct,sys
p=pathlib.Path(sys.argv[1]);(p/'bad.pack').write_bytes(b'T3PACK01'+struct.pack('<I',99999))
b=(p/'story.pack').read_bytes(); b=bytearray(b);struct.pack_into('<I',b,12+256,0xffffffff);(p/'bad-offset.pack').write_bytes(b)
PY
cc -std=c11 -Wall -Wextra -Werror -O2 -Isource source/pack.c tests/bad_pack_test.c -o "$tmp/bad"
"$tmp/bad" "$tmp/bad.pack" "$tmp/bad-offset.pack"
cc -std=c11 -Wall -Wextra -Werror -O2 -Isource source/model.c tests/model_test.c -lm -o "$tmp/model"
"$tmp/model"
node tests/demo.test.cjs
cp -r demo "$tmp/demo"
python3 tools/demo_model.py "$tmp/demo/models"
python3 tools/pack.py "$tmp/demo" "$tmp/demo.pack"
if test -f third_party/quickjs/quickjs.c; then
 q=third_party/quickjs
 for f in source/runtime.c source/pack.c source/model.c "$q"/quickjs.c "$q"/libregexp.c "$q"/libunicode.c "$q"/cutils.c "$q"/libbf.c; do
   cc -O2 -D_GNU_SOURCE -DCONFIG_VERSION='"2024-01-13"' -DCONFIG_BIGNUM -Isource -I"$q" -c "$f" -o "$tmp/$(basename "$f" .c).o"
 done
 cc -Isource tests/host.c "$tmp"/*.o -lm -ldl -lpthread -o "$tmp/host"
 "$tmp/host" "$tmp/demo.pack" "$tmp/save.json"
 mkdir "$tmp/loop" "$tmp/memory"
 printf 'while (true) {}' > "$tmp/loop/app.js"
 printf 'let a=[]; while(true) a.push(new Uint8Array(1024*1024));' > "$tmp/memory/app.js"
 python3 tools/pack.py "$tmp/loop" "$tmp/loop.pack"
 python3 tools/pack.py "$tmp/memory" "$tmp/memory.pack"
 cc -Isource tests/guard.c "$tmp"/*.o -lm -ldl -lpthread -o "$tmp/guard"
 "$tmp/guard" "$tmp/loop.pack" "$tmp/memory.pack" "$tmp/save.json"
 if test -f webcompat/modules/linkedom.mjs && test -f webcompat/modules/jquery.js; then
   python3 tools/pack.py webcompat "$tmp/web.pack"
   cc -Isource tests/webcompat.c "$tmp"/*.o -lm -ldl -lpthread -o "$tmp/browser"
   "$tmp/browser" "$tmp/web.pack" "$tmp/browser-save.json"
   if test -n "${SC_FORMAT_ZIP:-}"; then
     python3 tools/make-sugarcube-fixture.py "$SC_FORMAT_ZIP" "$tmp/sc"
     python3 tools/pack.py "$tmp/sc" "$tmp/sc.pack"
     cc -Isource tests/sugarcube.c "$tmp"/*.o -lm -ldl -lpthread -o "$tmp/sugarcube"
     "$tmp/sugarcube" "$tmp/sc.pack" "$tmp/sugarcube-save.json"
     python3 tools/pack-html.py "$tmp/sc/fixtures/sugarcube.html" "$tmp/imported.pack" --layers "$tmp/sc/models"
     "$tmp/sugarcube" "$tmp/imported.pack" "$tmp/imported-save.json"
     python3 tools/make-sugarcube-fixture.py "$SC_FORMAT_ZIP" "$tmp/large-sc" --large
     python3 tools/pack-html.py "$tmp/large-sc/fixtures/sugarcube.html" "$tmp/large-sc.pack" --layers "$tmp/large-sc/models"
     "$tmp/sugarcube" "$tmp/large-sc.pack" "$tmp/large-sc-save.json" lazy
     python3 tools/make-sugarcube-fixture.py "$SC_FORMAT_ZIP" "$tmp/many-sc" --many
     python3 - "$tmp" <<'PYTEST'
import pathlib,sys,zipfile
p=pathlib.Path(sys.argv[1])
f=p/'many-sc/fixtures/sugarcube.html'
s=f.read_text();s=s.replace('type="text/twine-javascript"></script>','type="text/twine-javascript">/*'+(" generic comment "*330000)+'*/ globalThis.scriptFixture=42;</script>',1);s=s.replace("</head>",'<script src="scripts/check.js"></script></head>',1).replace("Ready.","Ready. External: &lt;&lt;print globalThis.offlineProbe&gt;&gt; Script: &lt;&lt;print globalThis.scriptFixture&gt;&gt;",1);f.write_text(s)
with zipfile.ZipFile(p/'assets.zip','w') as z:
 z.writestr('root/scripts/check.js','globalThis.offlineProbe=new Uint8Array(readResource("img/test-162706.png",0,1))[0];')
 for i in range(162707):z.writestr(f'root/img/test-{i:06d}.png',b'x')
PYTEST
     python3 tools/pack-html.py "$tmp/many-sc/fixtures/sugarcube.html" "$tmp/many-sc.pack" --layers "$tmp/many-sc/models" --assets-zip "$tmp/assets.zip" --asset-prefix root
     cc -O2 -D_GNU_SOURCE -DCONFIG_VERSION='"2024-01-13"' -DCONFIG_BIGNUM -DJS_LIMIT='(40u*1024*1024)' -Isource -I"$q" -c source/runtime.c -o "$tmp/runtime40.bin"
     cc -Isource tests/sugarcube.c "$tmp/runtime40.bin" "$tmp/pack.o" "$tmp/model.o" "$tmp/quickjs.o" "$tmp/libregexp.o" "$tmp/libunicode.o" "$tmp/cutils.o" "$tmp/libbf.o" -lm -ldl -lpthread -o "$tmp/sugarcube40"
     "$tmp/sugarcube40" "$tmp/many-sc.pack" "$tmp/many-sc-save.json" combined
     python3 tools/make-sugarcube-fixture.py "$SC_FORMAT_ZIP" "$tmp/script-sc"
     python3 - "$tmp" <<'PYTEST'
import pathlib,sys
p=pathlib.Path(sys.argv[1])/'script-sc/fixtures/sugarcube.html'
s=p.read_text().replace('type="text/twine-javascript"></script>','type="text/twine-javascript">/*'+(' generic comment '*330000)+'*/ globalThis.scriptFixture=42;</script>',1)
s=s.replace("Ready.","Ready. Script: &lt;&lt;print globalThis.scriptFixture&gt;&gt;",1)
p.write_text(s)
PYTEST
     python3 tools/pack-html.py "$tmp/script-sc/fixtures/sugarcube.html" "$tmp/script-sc.pack" --layers "$tmp/script-sc/models"
     "$tmp/sugarcube" "$tmp/script-sc.pack" "$tmp/script-sc-save.json" script
   else
     echo 'SKIP: upstream SugarCube test; set SC_FORMAT_ZIP to the pinned release ZIP.'
   fi
 else
   echo 'SKIP: DOM/jQuery test; run tools/fetch-webcompat.sh to enable.'
 fi
else
 echo 'SKIP: actual QuickJS integration test; run tools/fetch-quickjs.sh to enable.'
fi
