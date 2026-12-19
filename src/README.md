# Track Master 4000

Open Track-Master-4000.html locally in a modern desktop browser to use the self-contained studio. The site is served from the repository root. Both embed the WebAssembly binary and worker. No server API, accounts, telemetry, environment variables, external scripts or audio uploads are required.

## Deploy
Upload only the five site files from the repository root to an HTTPS static host. GitHub Pages can serve the main branch from the root. The root must contain index.html, sw.js, manifest.webmanifest and both PNG icons. No build command is required. Serve sw.js as JavaScript and allow revalidation. Avoid caching index.html indefinitely. For local testing, run python3 -m http.server 8080 --directory .. and visit http://localhost:8080. Open the installed site once online before going offline. Installation options vary by browser. If a browser blocks installation, the downloadable HTML works separately. Updates activate once old tabs close.

Hosting must allow inline scripts and styles, Blob workers, Blob downloads and WebAssembly. A restrictive content security policy may need adjustment. Do not inject third-party tracking. Review bundled licenses and test in target browsers before a public launch.

## Use
Use a current desktop browser. Drag in mono or stereo WAV, AIFF, FLAC or MP3. Choose a track, then adjust controls. Apply to all copies settings and analyzes each track independently. Match level attenuates the louder version for playback. Difference subtracts the level-matched original from the master and may sound odd or quiet. The waveform shows file peaks before monitoring trim. Downloads always contain the master. EQ values show broad target corrections and peaks are estimates. All outputs are stereo 48 kHz 24-bit PCM WAV. Closing clears your session. No project recovery.

## Limits
This is a full-track in-memory engine with a fresh worker per render. A 5-minute song can need over 1 GB of available memory during rendering, more for high sample rates. Browser memory limits may terminate the tab. Start with one track on mobile. Long recordings and large batches may fail. ZIP is limited to under 4 GiB. Download completed files before closing. Very short or silent audio may fail the loudness gate. The host can log page requests. The offline cache contains only site assets.

## Build
With Emscripten 3.1.74 activated and Python 3 available, run sh build.sh in the src folder. To rebuild just the UI, run python3 assemble.py. The app uses vanilla JavaScript, no npm dependencies. engine/engine.h is the desktop DSP with a conditional progress hook. engine/web.cpp connects its API to a worker using Emscripten's in-memory filesystem. The browser package includes dependency notices under Privacy & credits.

To compare the native and WebAssembly defaults, compile g++ -O3 -std=c++17 engine/test.cpp engine/decode.cpp -o render and run ./render input.wav native.wav with a new output path. Import the same file into the site, download the default master and compare decoded PCM. During development the Linux native and Chromium exports for one 60-second 48 kHz stereo WAV matched byte for byte. Platform variations can affect rounding or dither.
