# Twine3DS native runtime foundation — milestone 1

A generic, original JavaScript host for original Nintendo 3DS homebrew. It is not a port or recreation of a particular game and contains no game files, assets, dialogue, or gameplay logic from third parties. The included small original story is a runtime smoke test.

## Implemented
* PC pack compiler and fixed-record on-disk sorted index, binary search without keeping the entire index or payload in RAM.
* C resource reader with checked bounds, per-read length caps, UTF-8 keys up to 255 bytes, packs below 2 GiB.
* QuickJS 2024-01-13 C host integration: 20 MiB JS heap target, 256 KiB JS stack cap, 2 CPU-second interrupt budget, 2 MiB max text read, 256 KiB save cap.
* Minimal JS bridge: readText(key), screen(title, body, choices), saveText(text), loadText(); scripts export onChoose(index) and onBack().
* Native console smoke-test frontend with D-pad, touch, A/B, L/R and START; placeholder text layout is ASCII-only. This is not Citro2D rendering yet.
* Save backup and recovery on subsequent load if the main save is absent.

## Tests and build
On Linux/macOS with a C compiler, Node and Python 3.9+:
```sh
tests/test.sh
tools/fetch-quickjs.sh
tests/test.sh
```
The Git repository uses a pinned QuickJS release under its own MIT license; run tools/fetch-quickjs.sh before building. tests/test.sh validates the C pack reader, Node bridge contract, actual QuickJS navigation, save reload, interrupt and memory guards. The fetch script supplies the interpreter dependency.

With devkitPro 3ds-dev installed:
```sh
tools/fetch-quickjs.sh
make -j2
python3 tools/pack.py demo story.pack
```
Copy twine3ds.3dsx and story.pack into /3ds/twine3ds/ on your SD card. Run from Homebrew Launcher. Use A to navigate, B to return, L/R to scroll, START to exit. Close/reopen to test save persistence. GitHub Actions workflow is provided for a desktop integration test and native artifact build.

## Validation status
Desktop C and actual QuickJS integration tests were run successfully. The devkitARM package server could not be accessed, so ARM/3DS compilation and hardware verification remain outstanding. The included workflow has not been run. This is source, not a confirmed 3DS executable. All memory ceilings are initial engineering targets, not measured hardware results. Review ARM-specific QuickJS compilation and heap use in a real hardware run.

## Next milestone
1. Boot actual QuickJS on old 3DS and measure peak memory, execution latency, job queue timing and save reliability.
2. Build a generic browser compatibility shim and run an original synthetic HTML/DOM test suite.
3. Add a generic Twine HTML importer and test with independently authored, minimal SugarCube stories.
4. Build a native text/layout renderer and image cache; profile the oldest hardware.
This runtime does not currently parse HTML, support SugarCube macros, jQuery, a browser DOM, CSS or canvas, or execute arbitrary browser games. No full game compatibility is claimed.
