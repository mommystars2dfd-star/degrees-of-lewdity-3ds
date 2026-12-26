#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p romfs release/cia build/makerom
cp cia-inputs/story.pack romfs/story.pack
if ! command -v makerom >/dev/null 2>&1; then
  curl -fsSL --retry 3 https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.19.0/makerom-v0.19.0-ubuntu_x86_64.zip -o build/makerom/tool.zip
  unzip -qo build/makerom/tool.zip -d build/makerom
  tool=$(find "$PWD/build/makerom" -type f -name makerom | head -1)
  test -n "$tool";chmod +x "$tool"
else
  tool=$(command -v makerom)
fi
"$tool" -f cia -o release/cia/twine3ds.cia -target t -elf cia-inputs/twine3ds.elf -rsf cia/app.rsf -icon cia-inputs/twine3ds.smdh
test -s release/cia/twine3ds.cia
python3 tools/check-cia.py release/cia/twine3ds.cia
