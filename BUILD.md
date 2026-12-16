# Floevale 2.1 | Native portable, Windows x64

C++17, Win32, GDI, WTS, WIC and Desktop Window Manager. No installer, browser, network client, subscription or updater. The executable uses a top-down 32-bit premultiplied BGRA DIB per display and a non-activating, click-through layered window. The interface, quick menus, tray and reset dialogue have Russian, English and Kazakh translations. Visual assets are procedurally drawn; the original multiresolution icon is reproduced by tools/icon.cpp. Unmodified
Open Sans faces (regular, semibold and bold) are included as executable
resources under Apache-2.0 (see Notices/). They are loaded with
AddFontMemResourceEx for this process only and are never installed.

## Building

Use an x86-64 MinGW-w64 compiler. A tested cross-build environment is GCC 14-win32 (Debian trixie), MinGW-w64 12.0.0, binutils 2.44. Run from the extracted root.

Linux:
```sh
CXX=x86_64-w64-mingw32-g++-win32 PP=x86_64-w64-mingw32-gcc-win32 bash build.sh
python3 tests/audit.py
g++ -std=c++17 -O3 tests/check.cpp -o build/check
./build/check
```

Windows / MSYS2 MINGW64 shell with the x64 toolchain already available:
```sh
CXX=g++ WINDRES=windres PP=gcc bash build.sh
g++ -std=c++17 -O3 tests/check.cpp -o build/check.exe
./build/check.exe
```

The output is dist/Floevale.exe. No runtime sidecar DLLs are needed apart from the Windows system DLLs. The bundled binary was cross-compiled, not built in MSYS2. The audit expects the system MSVCRT target used by the release toolchain. UCRT toolchains can import alternative system DLLs and require an independent audit. For a debug build omit -s and add -g. To regenerate the bundled icon separately, compile tools/icon.cpp with the host C++ compiler and run it from this folder.

Optional validation:
```sh
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer tests/check.cpp -o build/check-san
ASAN_OPTIONS=detect_leaks=0 ./build/check-san quick
./build/check pictures
```

The picture mode creates synthetic scene*.ppm frames in build/. It never captures a real display. The bench measures native standalone simulation plus software rasterization, not Windows composition or achieved frame rate. The optional folder qa/ holds sanitized, non-personal test logs only; no operating system images or Wine prefix are included.

### Cross-compiled software renderer check

```sh
mkdir -p build
x86_64-w64-mingw32-g++-win32 -std=c++17 -O3 -mtune=generic -static -s tests/render-win.cpp -lgdi32 -luser32 -lshell32 -ldwmapi -lwtsapi32 -lole32 -lwindowscodecs -luuid -o build/render-win.exe
```

Run the test binary locally on Windows or with a 64-bit Wine launcher. The code draws into a fresh buffer (1366 × 768, fixed seed, 15 FPS, 185% scale for particles), cycles through 3 → 1 → 2 → 3 → 0 and checks for visible and high-alpha pixels. It does not read another window or use a real screen.

### Optional WIC tests with throwaway synthetic data

For a local Windows test build with MinGW-w64 or a disposable Wine prefix, from the source root:
```sh
CXX=x86_64-w64-mingw32-g++-win32
mkdir -p build
"$CXX" -std=c++17 -O2 -Wall -Wextra -Wpedantic -s -static -Wl,--no-insert-timestamp tests/wic.cpp -lole32 -lwindowscodecs -luuid -o build/wic.exe
cd build
convert -size 640x360 xc:'#95cdf4' -fill '#152043' -draw 'polygon 0,173 98,185 187,114 288,196 350,141 450,172 571,130 639,180 639,359 0,359' -strip PNG24:test.png
convert test.png -strip -quality 88 test.jpg
convert -size 320x180 xc:'#052c4b' -strip PNG24:plain.png
# Run wic.exe on Windows or invoke it via the installed Wine 64-bit launcher.
```

These fixture commands use ImageMagick 6 and only generate tiny test landscapes. With version 7 replace "convert" with "magick". No desktop setting is modified by the test; the executable reads test.jpg, test.png and plain.png from its current working directory. It tests in-memory WIC decoding, not the system wallpaper source. Do not run the test in a folder containing any real files with these names.

## Components

- src/config.hpp: strict bounded parser/serializer, language and display settings, calendar periods.
- src/ui-font.hpp: process-private registration of embedded fonts, no files extracted.
- src/i18n.hpp: in-process translations, stable EN/RU/KK language IDs.
- src/world.hpp: fixed step 1/90 s, capped catch-up, window-ledges, visibility, drift bins, mouse stroke, melting, falling clumps and water beads.
- src/pixels.hpp: procedural artwork, premultiplied blending, dirty 32×32 tiles, bounded sprite cache.
- src/festival.hpp: animated fir, seasonal countdown, fireworks, pumpkins, local snowmen.
- src/render.hpp: scene compositing, depth and foreground masks.
- src/winbase.hpp: portable settings file with one-way read of a sibling Porosha.ini, monitor enumeration, DWM rectangles, layered rendering.
- src/relief.hpp: low-resolution contour tracing and dynamic height field. The algorithm estimates a contrast ridge, not a whole-image depth map.
- src/wallpaper.hpp: on-demand local-only image loading from the OS wallpaper setting. File and dimensions are capped, decoding via WIC is in memory. Session contour coordinates are not serialized. No screenshot API is needed.
- src/panel.hpp: double-buffered monochrome panel, label fitting, hit areas, the preserved top landscape, nonblocking reset confirmation.
- src/main.cpp: tray, input, power and session events, waitable timer and event loop.
- tests/check.cpp: deterministic tests, corner cases, software benchmark.
- tests/render-win.cpp: a Windows target test of isolated pixel output for every weather mode.
- tests/wic.cpp: optional Windows Imaging Component tests on disposable PNG / JPEG data.
- tests/audit.py: static PE/manifest/import audit, using only Python's standard library.

## Wallpaper accumulation and cold-start checks

```sh
mkdir -p build/fixtures
g++ -std=c++17 -O3 tests/relief-regression.cpp -o build/relief-regression
./build/relief-regression
(cd build/fixtures && ../relief-regression fixtures)
(cd build/fixtures && for n in ridge-dark ridge-light; do
  convert "$n.ppm" -type TrueColor -strip "BMP3:$n.bmp"
  convert "$n.ppm" -strip "PNG24:$n.png"
  convert "$n.ppm" -strip -quality 89 "$n.jpg"
done)
x86_64-w64-mingw32-g++-win32 -std=c++17 -O2 -static tests/relief-regression.cpp -lole32 -lwindowscodecs -luuid -o build/relief-wic.exe
```

Run `../relief-wic.exe wic` in `build/fixtures` on Windows, or with a 64-bit Wine loader.
The WIC route uses generated images only. It reads six local test fixtures, checks
measured contour placement and renders their snow banks. It does not set wallpaper.
The software fixture measures deposited pixels separately from moving flakes and the
preview guide. `relief-regression pictures` also outputs before/after PPM frames;
`quick` skips the 15-minute simulation stress run. ImageMagick is needed only to
encode three fixture formats. The application does not depend on it.

## Language and layout checks

```sh
mkdir -p build
# Run build.sh first, to generate build/res.o with the embedded fonts.
x86_64-w64-mingw32-g++-win32 -std=c++17 -O2 -static tests/panel-layout.cpp build/res.o -lgdi32 -luser32 -ldwmapi -lole32 -o build/panel-layout.exe
```

Run the test on Windows or with a 64-bit Wine launcher. It measures real GDI text boxes and verifies unambiguous control hit areas on each page with all three languages, multiple sizes, enabled, disabled and error states. It paints only to a private DIB, and doesn't capture the desktop or read local files.

## Windows acceptance checklist

1. Run from an ordinary user folder containing spaces and Cyrillic, without elevation. Verify no first-run installer or updater. Check that the INI stays next to the executable; read-only locations must show an in-memory status.
2. In a disposable test folder, place a known legacy Porosha.ini next to the EXE. First run should create Floevale.ini with the legacy preferences. Change a setting and verify that the old file is byte-identical. On the next run the new INI must win. Try an INI with read-only attribute.
3. Switch languages in the footer and tray. Verify all three persist and that reset never switches language. On a 125%, 150% and high-DPI compact display, check long Kazakh labels and native menu selections.
4. Switch modes using both the panel and tray. Check wind direction, intensity, opacity, size, speed, drift height and melting. Change settings and reopen to check persistence.
5. Put several ordinary windows across each other. Wait for snow above visible edges and near the taskbar. Move, resize, minimize and restore. Confirm clicks on the content pass through the weather layer and no unrelated window obtains focus.
6. Test 100%, 125%, 150% and 200% DPI; test a display left of the primary, a display above it, disconnect and reconnect. Check the monitor-specific selector, per-display pause and taskbar edge.
7. Check lock/unlock, display off/on, suspend/resume, battery and AC, fullscreen and borderless desktop. Check the notification icon returns after Explorer restarts.
8. Press Pause while snow is visible. Check the entire overlay vanishes but settings stay open; resume and verify banks return. On a fresh launch look for snow entering from above with increasing density. Quickly hiding or reopening settings should not replay that sequence. Enable a manual ledge on tab F4, move and resize it; check occlusion and deposits.
9. On a test account with non-sensitive local wallpaper, opt in to F4 → «Прочитать обои», check a contrasting landscape, let real snow settle for roughly 30–45 seconds, then try moving the settings window, sweeping the bank, toggling pause, vertical adjustment and disabling it. Check no path, image or contour is saved or read on the next launch. Test unsupported/missing backgrounds and system wallpaper change broadcasts.
10. Select Stop/Exit and confirm no worker remains. No administrator, service or startup configuration is expected.

Reference for observed behavior only: https://snowhush.app/ and https://github.com/mbezruchko/Snowhush . This is an independent implementation without code or graphics from that project. Notices for the compiler runtime are included in Notices/.

### Win32 lifecycle harness

In a disposable Windows test folder or a temporary Wine prefix, build and run:

```sh
# build.sh must have generated build/res.o first.
x86_64-w64-mingw32-g++-win32 -std=c++17 -O2 -static tests/win-app.cpp build/res.o \
    -lgdi32 -luser32 -lshell32 -ldwmapi -lwtsapi32 -lole32 -lwindowscodecs -luuid -o build/win-app.exe
```

Create an empty file named `DISPOSABLE-FLOEVALE-QA` in the working directory
before running the harness. Start it only in a disposable folder without existing
Floevale.ini or Porosha.ini and with one virtual display. This starts the release
App implementation, supplies a generated contour, and verifies identical deposits
after a work-area notification, pause/resume, hide/reopen and shutdown. It never
reads or sets the real wallpaper. The public branch retains the 2.0 portable
archive; verify either archive with dist/SHA256SUMS.txt.
