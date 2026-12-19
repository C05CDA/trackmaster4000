# Track Master 4000

[Open Track Master 4000](https://c05cda.github.io/trackmaster4000/)

Free local audio mastering in the browser. Audio stays on the device. Drag in a mix, audition the result at matched loudness and download a 24-bit stereo WAV.

## Editing the site

- Edit the interface in [src/template.html](src/template.html) and [src/app.js](src/app.js).
- The background worker lives in [src/worker.js](src/worker.js). The mastering algorithms are in [src/engine/engine.h](src/engine/engine.h).
- For interface changes run `cd src && python3 assemble.py` from the repository root. The compiled WebAssembly module is included.
- For C++ changes activate Emscripten 3.1.74 and run `cd src && sh build.sh` from the repository root.

Preview from the root with `python3 -m http.server 8080`. Open http://localhost:8080/ and test a local file. Commit the edited source, regenerated index.html and sw.js together. Include src/module.js when rebuilding the engine. GitHub Pages serves the root. Close old tabs to let offline caches update.

See [build notes and limitations](src/README.md) and [dependency licenses](src/licenses/).
