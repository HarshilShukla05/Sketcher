# Third-party software in the Sketcher demo

| Component | Licence and source |
| --- | --- |
| Clipper 6.4.2, Angus Johnson | Boost Software License 1.0. See the notices in `Sketcher/SketcherGUI/src/clipper.cpp` and `Sketcher/SketcherGUI/include/clipper.hpp`. [Licence text](https://www.boost.org/LICENSE_1_0.txt) |
| TinyObjLoader, Syoyo Fujita and contributors | MIT. The full text is in `Sketcher/SketcherGUI/include/tiny_obj_loader.h`. |
| Qt Base 6.8.2 and Qt's WebAssembly loader | Qt's open-source terms apply. The distributed `qtloader.js` declares GPL-3.0-only as its open-source option. The corresponding Qt Base source contains the applicable notices, bundled library and font licences, and build scripts. [Qt Base source](https://download.qt.io/archive/qt/6.8/6.8.2/submodules/qtbase-everywhere-src-6.8.2.tar.xz) |
| Emscripten 3.1.56 and its generated runtime | Emscripten's MIT and University of Illinois/NCSA terms and its bundled component licences apply. [Compiler source and licence](https://github.com/emscripten-core/emscripten/tree/3.1.56) |

Harshil Shukla authorized GPLv3 for his original Sketcher source. The accompanying `LICENSE` covers that source. Third-party notices retain their terms. The browser build uses code and Qt's runtime resources. Existing models in `Sketcher/assets/` and `Sketcher/data/` have no licence grant from this release and are excluded from the browser bundle.

The v0.1.0 release provides corresponding Sketcher and Qt Base sources alongside the runtime ZIP. Preserve the source links beside any hosted copy of the demo. Qt Base was used unmodified from the single-threaded 6.8.2 binary kit.
