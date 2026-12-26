# Twine3DS native runtime foundation — milestone 1

A generic, original JavaScript host for original Nintendo 3DS homebrew. It is not a port or recreation of a particular game and contains no game files, assets, dialogue, or gameplay logic from third parties. The included small original story is a runtime smoke test.

## Implemented
* PC pack compiler and fixed-record on-disk sorted index, binary search without keeping the entire index or payload in RAM.
* C resource reader with checked bounds, per-read length caps, UTF-8 keys up to 255 bytes, packs below 2 GiB.
* QuickJS 2024-01-13 C host integration: 20 MiB JS heap target, 256 KiB JS stack cap, 2 CPU-second interrupt budget, 2 MiB max text read, 256 KiB save cap.
* Minimal JS bridge: readText(key), screen(title, body, choices), saveText(text), loadText(), setModel(layerKeys), clearModel(); scripts export onChoose(index) and onBack().
* Dual-screen smoke test: top screen shows a layered model when enabled, otherwise text; bottom screen shows text and choices during model display. Original robot test fixture generated at build time. D-pad, touch, A/B, L/R and START; ASCII-only text.
* Save backup and recovery on subsequent load if the main save is absent.

## Tests and build
On Linux/macOS with a C compiler, Node and Python 3.9+:
```sh
tests/test.sh
tools/fetch-quickjs.sh
tests/test.sh
```
The source release includes vendored QuickJS under its own MIT license. tests/test.sh validates the C pack reader, Node bridge contract, actual QuickJS navigation, save reload, interrupt and memory guards. The fetch script is only needed if the vendored dependency is removed.

With devkitPro 3ds-dev installed:
```sh
tools/fetch-quickjs.sh
make -j2
python3 tools/demo_model.py demo/models
python3 tools/pack.py demo story.pack
```
Copy twine3ds.3dsx and story.pack into /3ds/twine3ds/ on your SD card. Run from Homebrew Launcher. Use A to navigate, B to return, L/R to scroll, START to exit. Close/reopen to test save persistence. GitHub Actions workflow is provided for a desktop integration test and native artifact build.

## Validation status
Desktop C and actual QuickJS tests, including heap/time guards, passed. GitHub Actions successfully compiled the initial runtime for ARM (run 2); hardware verification remains outstanding. The layered-model change requires its own native build and hardware validation. All memory ceilings are initial engineering targets, not measured hardware results. Review ARM-specific QuickJS compilation and heap use in a real hardware run.

## Next milestone
1. Boot actual QuickJS on old 3DS and measure peak memory, execution latency, job queue timing and save reliability.
2. Build a generic browser compatibility shim and run an original synthetic HTML/DOM test suite.
3. Add a generic Twine HTML importer and test with independently authored, minimal SugarCube stories.
4. Build a native text/layout renderer and image cache; profile the oldest hardware.
An experimental browser facade now parses HTML with Linkedom and executes real jQuery and the unmodified upstream SugarCube 2.36.1 engine. The independently authored fixture exercises standard macros, DOM navigation and history rollback. Real-time timer scheduling and persistent localStorage have desktop integration coverage, including saving and loading via SugarCube Save.slots across runtime restarts. Timers are driven by the native frame loop; sessionStorage remains session-only. The native DOM adapter supports text, links, buttons, text inputs, basic checkbox/radio/select handling and explicitly marked RGBA model layers. The SugarCube fixture verifies textbox, model graphics and links; checkbox/radio/select support is preliminary. CSS layout, canvas, arbitrary forms, and full browser game compatibility remain unimplemented. No third-party game material is included or tested.

## Experimental compatibility fixture
```sh
tools/fetch-quickjs.sh
tools/fetch-webcompat.sh
tools/fetch-sugarcube.sh /tmp/sugarcube.zip
SC_FORMAT_ZIP=/tmp/sugarcube.zip tests/test.sh
python3 tools/make-sugarcube-fixture.py /tmp/sugarcube.zip /tmp/sugarcube-fixture
python3 tools/pack.py /tmp/sugarcube-fixture story.pack
```
The CIA now embeds the integrated SugarCube demonstration by default. The legacy JS-only demonstration remains a separate .3dsx artifact. The original training model changes its equipment from actual SugarCube state, and a native keyboard edits a real SugarCube textbox. The native CI artifact also includes the separate smoke-test pack. Browser storage is a bounded 256 KiB JSON map with temp/backup replacement, stored separately from the native bridge save file and namespaced by a stable browser storage key (defaults to document title). Hardware SD power-loss durability and larger save quotas have not been verified. To run it once the Homebrew Launcher build is working, replace only the test story.pack in the SD-card installation and back up any previous test saves. This is not an installable game; it contains an original three-passage fixture, opens the real engine, and adapts its text and links to the current native console UI. The top-screen model is explicitly selected by ordered HTML img elements with data-native-layer and a models/*.rgba or models/*.rle resource key. No automatic inference of arbitrary web artwork is performed.

## Model display API
Call setModel([resourceKey, ...]) to composite up to 16 ordered, full-screen 400x240 straight RGBA layers. Each layer is read on demand and freed immediately; one opaque framebuffer is retained. Use clearModel() to return to standard story layout. The generated robot model is an original fixture for testing layered rendering, not a game-specific character model. Native UI is a console smoke test, not the future styled layout.


## Native controls and model demonstration
Install the CIA using FBI. On the original fixture, select Continue to display the original robot and expose the Call sign text field. Press A on the field to use the 3DS software keyboard, choose Open model, and toggle gear. Save test uses SugarCube's real Save.slots API. On relaunch, Load test restores the selected passage and model state. Use L/R to scroll, B for history, D-pad or touch to select, and START to return to HOME. If an external story.pack exists it takes precedence over the embedded test.

## Pack a small, independently authored self-contained HTML export
On a computer with Python 3.9+:
```sh
tools/fetch-webcompat.sh
python3 tools/pack-html.py my-export.html story.pack --layers my-rgba-layers
```
Place the resulting story.pack in /3ds/twine3ds/ (back up other packs and saves first). The optional layers directory can contain 400x240 RGBA layers or lossless RLE1 compressed layers. The image converter accepts .rgba or .rle output extensions. To convert an independently supplied PNG:
```sh
python3 -m pip install Pillow
python3 tools/image-layer.py my-image.png my-rgba-layers/body.rgba
```
The importer now externalizes escaped passage bodies into individual resource records and loads them lazily through DOM textContent getters. The desktop compiler accepts up to 128 MiB input, with a 2 MiB limit on the resulting startup HTML and individual text payloads. Local relative external JavaScript may be provided through an assets ZIP; remote references are rejected. It does not convert arbitrary CSS, infer sprite positions, or establish compatibility with arbitrary browser games.


## Bounded resource access and memory diagnostics
`resourceSize(key)` returns a byte count or null. `readResource(key, offset, length)` returns an ArrayBuffer of a bounded range (maximum 256 KiB per call), without loading the full file. The pack index remains seekable on SD. The C host tracks QuickJS allocation high water and payload bytes read. A regression fixture has 99 passages and approximately 7.1 MB of passage text; its measured desktop cold-start resource payload was approximately 1.0 MB and QuickJS peak about 9.1 MB. These measurements are not physical hardware measurements, and startup metadata, global scripts, active passage output, and total DOM remain memory-limited.

## Large-catalog and native PNG support
The pinned SugarCube 2.36.1 engine has an experimental generic compact registry for exports above 1,000 passages. It replaces only the regular-passage storage mechanism and constructs passage objects on demand; special widget/init passages and actual story code keep their normal initialization. The 16,984-passage / 162,707-artificial-asset desktop stress test passed. The compact registry retains up to 128 materialized regular passages; callers relying on persistent custom mutations to evicted passage objects or enumerating the entire registry may need additional compatibility work.
Local PNG assets (max encoded size 2 MiB, decoded maximum 1,048,576 pixels) can be decoded on demand, alpha blended and aspect-fitted onto the upper screen. Explicit data-native-layer images are rendered in order; otherwise the first accessible local PNG in the current passage is displayed. This is not arbitrary CSS layout or canvas emulation.
The desktop compiler accepts a local ZIP of assets without extracting it: `python3 tools/pack-html.py export.html story.pack --assets-zip assets.zip --asset-prefix root-directory`. Local relative .js script references can execute in document order if the scripts are present in the pack and within the text limit. No network access or arbitrary filesystem access is exposed to JavaScript.
The native build reserves 8 MiB of linear memory and sizes the QuickJS heap from the actual normal heap, preserving a 10 MiB native reserve and a 40 MiB JS ceiling. Desktop guard tests remain at 20 MiB. This heap allocation is not yet verified on a physical console.

Large user-script/style blocks in the story container are stored separately and supplied on demand to the unchanged upstream scripting path; scripts have an 8 MiB per-resource ceiling, text/style remains bounded to 2 MiB. The combined synthetic benchmark (16,984 passages, 35.85 MB text, 162,707 indexed assets and a 5.6 MB comment-heavy script) peaked at 25.5 MB QuickJS heap under a 40 MiB desktop test budget. The real game-specific JavaScript complexity and canvas/CSS usage are not represented by that synthetic script and full compatibility is not established.
