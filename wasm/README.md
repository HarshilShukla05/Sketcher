# Sketcher for WebAssembly

Sketcher runs as the original C++17 / Qt Widgets application in a browser. The main view uses desktop OpenGL 3.3 or WebGL2 through OpenGL ES 3. The browser-only Robot guide draws an optional numbered overlay in the sketch editor. Clicking the canvas still creates the geometry through Sketcher's usual tools.

## Build

Install Qt **6.8.2** for the desktop and the **wasm_singlethread** kit through the Qt installer or aqt. Qt 6.8 uses **Emscripten 3.1.56**. Install CMake, Ninja and Node. Activate the matching compiler in the build shell.

```sh
./emsdk/emsdk install 3.1.56
./emsdk/emsdk activate 3.1.56
. ./emsdk/emsdk_env.sh
export QT_WASM=/path/to/Qt/6.8.2/wasm_singlethread
export QT_HOST_PATH=/path/to/Qt/6.8.2/gcc_64
make demo
```

`wasm/dist/` contains the standalone runtime and manifest. `make demo` builds with `-Os`, applies `wasm-opt -Oz` from emsdk and reports Brotli sizes at quality 11. It checks the portfolio limits before making the manifest. The byte counts in the manifest describe the files on disk.

## Verify

```sh
cmake -S Sketcher -B build-native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-native
./build-native/Sketcher
cmake -S Sketcher/tests -B build-geometry -G Ninja
cmake --build build-geometry
ctest --test-dir build-geometry -V
emcmake cmake -S Sketcher/tests -B build-geometry-wasm -G Ninja
cmake --build build-geometry-wasm
ctest --test-dir build-geometry-wasm -V
npm --prefix wasm ci
npx --prefix wasm playwright install chromium
npm --prefix wasm test
```

Set `CHROMIUM_BIN` to use a system Chromium. The tests mount on `/projects/sketcher/demo/`, create two polygons using actual pointer input, assert the union and extrusion, and round-trip OBJ and STL. `?test` enables a read-only snapshot and frame counter in the app's iframe for the tests. The fixture also checks Escape and a second mount.

## Add to the portfolio

Copy the ZIP's runtime files to `public/demos/sketcher/`. At `/projects/sketcher/demo/`, import `/demos/sketcher/demo.js` on the visitor's **Start** click, and call `mount(el, { theme, reducedMotion, onStatus })`. Use `unmount()` on navigation or a theme switch. The host can listen for `sketcher-error` to show its fallback video when startup fails. The returned app lives in a same-origin iframe. Removing it releases the Qt runtime, WebGL contexts and listeners. The panel inherits the host's theme tokens. The page handles keyboard shortcuts outside the iframe.

Serve `.wasm` with `application/wasm`, enable Brotli if your host supports it, and cache the static bundle by version. The page needs no special cross-origin headers. Browser uploads are written to temporary in-memory files, parsed with `FileConverter`, and deleted. Saves go through the same serializer and are downloaded directly. The app does not upload user files or send analytics.

OBJ covers indexed meshes and wire models. STL requires triangle faces and uses model units. For extrusion, choose a single region with no holes. The sketch area expects pointer input, and the adjacent HTML help lists the steps and controls. The Qt canvas uses a mouse-first editor. See [the licence notices](THIRD_PARTY.md) for the corresponding source and redistribution details.

## Fallback video

The 35.58-second fallback is real desktop footage from the earlier Linux repair. Draw two overlapping triangles and finish each outline. Switch from Intersection to Union, enter an extrusion depth of 96, then drag and zoom to inspect the star prism. The public release provides the 1280 × 762 silent MP4 and its JPEG poster.
