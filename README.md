# Sprixion

Sprixion is a pixel art and frame-by-frame animation editor for Windows and Linux. Draw sprites, preview motion, and export a sprite sheet with frame timing and tags. Version 0.1 is built with C++20 and Qt 6 Widgets and includes English and Turkish interfaces.

[Quick start](#quick-start) · [Keyboard shortcuts](#keyboard-shortcuts) · [Build from source](#build-from-source) · [Project format and limits](#project-format-and-limits)

![Sprixion workspace showing a knight sprite, color palette, animation preview, and six-layer timeline](examples/workspace.png)

## Quick start

1. Open **File → Example · Knight** to explore a ten-frame animation with six layers. Press **Space** to play or pause.
2. Click a timeline cell to select a layer and frame. Use the eye, lock, and opacity controls on the layer row. Press **Ctrl+D** to make an independent copy of the frame.
3. Pick a color and press **B** to draw. Adjust brush size, opacity, and dithering in the top toolbar. Try **M** for horizontal symmetry and **O** for onion skinning.
4. Save the editable project with **Ctrl+S**. Use **File → Export frame as PNG** for a single frame or **File → Export sheet and JSON** for the whole animation.

Each project tab has its own undo history. Opening a PNG creates a single-layer project. Switch languages under **Edit → Language**. Sprixion remembers your choice.

### Example files

- [Knight project](examples/hero_knight.sprixion)
- [Robot walk project](examples/walk.sprixion) · [PNG sprite sheet](examples/walk.png) · [JSON frame data](examples/walk.json)

## Keyboard shortcuts

| Action | Shortcut |
|---|---|
| New, open, save, save as, close tab | Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S, Ctrl+W |
| Select, pencil, eraser, fill, eyedropper | S, B, E, K, I |
| Line, rectangle, ellipse, hand | L, R, U, H |
| Sample color, pan canvas | Right-click, middle-button drag |
| Zoom, fit canvas | Scroll wheel or `+` / `-`, F |
| Horizontal symmetry, pixel grid, onion skinning, show all panels | M, G, O, Tab |
| Select all, deselect, clear selection | Ctrl+A, Ctrl+Shift+A, Delete |
| Insert blank frame, duplicate frame, play or pause | Alt+N, Ctrl+D, Space |
| Previous or next frame | Comma or period |
| Navigate cells, rename layer (timeline focused) | Arrow keys, F2 |
| First or last frame (timeline focused) | Home or End |
| Undo, redo | Ctrl+Z, Ctrl+Shift+Z or Ctrl+Y |
| Resize canvas | Ctrl+Alt+C |
| Export frame, export sheet with JSON | Ctrl+E, Ctrl+Shift+E |

## Build from source

Install a C++20 compiler, CMake 3.22+, Ninja, Qt 6.4+ (Widgets, Svg, Test), and libarchive development files. On Arch Linux, install `base-devel cmake ninja qt6-base qt6-svg libarchive`. Set `CMAKE_PREFIX_PATH` if CMake cannot locate Qt.

On Windows, open an x64 MSVC Developer PowerShell and add the Qt `bin` directory to `PATH`. If you use vcpkg, replace the first command below with `cmake --preset release "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake"`.

Run these commands from the repository root.

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Launch the app with `./build/release/Sprixion --knight` on Linux or `.\build\release\Sprixion.exe --knight` on Windows. You can also pass `--demo` or `examples/hero_knight.sprixion`.

The release preset generates `build/release/compile_commands.json` for IDE integration. Use the `debug` preset for debug builds in `build/debug`.

See the [packaging workflow](.github/workflows/packages.yml) for Windows and Linux builds and the [Linux packaging script](packaging/linux.sh) for AppImage creation. Give the AppImage execute permission before running it. If FUSE is unavailable, use `--appimage-extract-and-run`.

## Tests and benchmarks

CTest runs the Qt acceptance suite offscreen. It covers drawing tools, layers, undo and redo, project round trips, PNG and JSON exports, and playback. Linux also runs an interrupted-save test.

The optional benchmark measures compositing and in-memory 4× scaling for a 256 × 256 project with eight layers and 24 frames. It excludes display and input latency.

```sh
cmake --build --preset release --target sprix_benchmark
./build/release/sprix_benchmark
```

On Windows, run `.\build\release\sprix_benchmark.exe` instead of `./build/release/sprix_benchmark`.

## Project format and limits

- **Projects** use a version 1 ZIP archive containing `document.json` and `cells/<frame-id>-<layer-id>.png`. Layers run from bottom to top with opacity from 0 to 255. Sprixion writes to a temporary file before committing a save.
- **Sprite sheets** arrange frames left to right, then top to bottom. The JSON records each frame’s zero-based `index`, persistent `id`, top-left coordinates `x` and `y`, dimensions `w` and `h`, duration in milliseconds (`durationMs`), and `tag`. If the final write fails, export both files again.
- **Undo history** lasts for the current session. The editor shares 32 × 32 pixel tiles and copies them on write. History retains up to 128 steps with an approximate 128 MiB budget, always keeping the latest step.
- **Project limits** are 2,048 pixels per side, 512 frames, 128 layers, and 65,536 tile positions across the project. The combined limit prevents reaching every maximum at once. Shrinking the canvas crops the right and bottom edges.

## Development

Start with [Contributing](CONTRIBUTING.md) and the [testing guide](docs/development/testing.md). See the [roadmap](docs/product/roadmap.md), [architecture](docs/architecture/overview.md), [project format](docs/architecture/project-format.md), [release checklist](docs/development/releases.md) and [changelog](CHANGELOG.md).
