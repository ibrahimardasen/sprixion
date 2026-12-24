# Verification and performance

Follow [the contributor guide](../../CONTRIBUTING.md) for a release build. The debug preset uses a separate build tree. Run `cmake --preset debug`, `cmake --build --preset debug` and `ctest --preset debug`. On Windows use an x64 MSVC developer shell and the vcpkg toolchain as in [CI](../../.github/workflows/ci.yml).

## Review by risk

| Change | Evidence |
| --- | --- |
| Drawing and history | Add the smallest failing case first. Compare exact ARGB pixels, undo, redo and no-op behavior. Include selection and locked layers. |
| Timeline and playback | Check mixed durations, loop boundaries, pause, restart and independent tabs. Use a controlled clock for timing changes. |
| Persistence | Open both [v1 examples](../../examples), save to temporary copies, reopen and compare IDs, layers, tags, timing and pixels. Check corrupt input and interrupted writes. |
| UI | Run the offscreen suite and manually exercise keyboard, mouse, resizing, high DPI and both languages. Record OS, scale and screenshots. |
| Export | Compare frame pixels to atlas regions, validate JSON and check partial failure behavior. Keep overlays out of exported images. |

The `acceptance` executable is `checks`. It exercises core, I/O and Qt interactions together. Linux adds `interrupted_save`, which limits file size in its own process. Keep tests isolated from user settings and original examples. Add focused suites when a subsystem needs independent setup. Manual QA remains necessary for real display and input behavior.

PR checks cover GCC, Clang with AddressSanitizer and UndefinedBehaviorSanitizer, Windows MSVC, changed-line formatting and selected bugprone clang-tidy rules across `src/` and `tests/`. The sanitizer job disables leak detection. There is no coverage or speed threshold yet.

## Baseline at a06cc34 (v0.1.0)

Run the following after configuring the release preset.

```sh
cmake --build --preset release --target sprix_benchmark
./build/release/sprix_benchmark
```

Local Linux x86-64, AMD Ryzen 7 4800H, GCC 16.2.1, Qt 6.12.1, Ninja Release. Each run measures CPU compositing and 4× in-memory QImage drawing over 24 frames at 256×256 with eight layers. Five warm-up iterations precede 120 samples.

| Run | Median (ms) | p95 (ms) |
| --- | ---: | ---: |
| 1 | 4.23 | 4.86 |
| 2 | 4.23 | 4.70 |
| 3 | 4.31 | 4.72 |

Compare the same fixture on the same machine and build configuration, recording at least three runs before and after a change. This excludes presentation, input, onion skins, preview and file I/O. Do not infer application FPS. Future measurements should include peak memory, launch time and latency for small (32×32, 4 layers, 12 frames), medium (128×128, 8, 32), large (256×256, 16, 60) and stress (512×512, 8, 32) projects.
