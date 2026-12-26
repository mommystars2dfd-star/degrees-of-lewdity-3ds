# Generic browser passthrough foundation

The goal is to execute original, independently supplied browser scripts without reimplementing their game logic. This is not a Twine macro rewrite.

The pack has a minimal original HTML page, an ES-module loader backed by the resource pack, a reusable browser facade, unmodified Linkedom 0.18.12 (MIT) and jQuery 3.7.1 (MIT). The test confirms QuickJS loads the actual libraries, initializes jQuery, selects DOM elements, changes text, dispatches events and uses a basic Storage facade.

Run tools/fetch-webcompat.sh and tests/test.sh. Native branch artifacts include a separate webcompat story.pack for hardware tests, not a specific game.

Remaining limitations: no full CSS layout, canvas, media, IndexedDB, URL implementation, persistent Web Storage, network, accurate Internet timer scheduling, or complete browser event compatibility. The currently implemented storage is in-memory, timer jobs are explicitly drained by the fixture, DOM assets are not rendered natively, and loading a large browser game has not been validated. No actual game's scripts or assets are included.
