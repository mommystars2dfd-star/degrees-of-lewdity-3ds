#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p romfs release/cia
cp release/3ds/twine3ds/story.pack romfs/story.pack
if ! command -v makerom >/dev/null 2>&1; then
  mkdir -p build/makerom
  curl -fsSL --retry 3 https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.19.0/makerom-v0.19.0-ubuntu_x86_64.zip -o build/makerom/tool.zip
  unzip -qo build/makerom/tool.zip -d build/makerom
  tool=$(find "$PWD/build/makerom" -type f -name makerom | head -1)
  test -n "$tool";chmod +x "$tool"
else
  tool=$(command -v makerom)
fi
icon=$(find "$DEVKITPRO" -name default_icon.png -print -quit)
test -f "$icon"
smdhtool --create "Twine3DS" "Generic dual-screen runtime test" "Twine3DS" "$icon" build/twine3ds.smdh
"$tool" -f cia -o release/cia/twine3ds.cia -target t -elf twine3ds.elf -rsf cia/app.rsf -icon build/twine3ds.smdh
test -s release/cia/twine3ds.cia
