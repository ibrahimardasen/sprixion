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

## Playback timing (#3)

Run `ctest --preset release -V -R acceptance`. The controlled acceptance test measures 2 loops of 40/100/60 ms frames with 10 ms simulated render per frame (400 ms expected).

| Scheduler | Elapsed | Drift |
| --- | ---: | ---: |
| Former (before) | 460 ms | +60 ms |
| New (after) | 400 ms | 0 ms |

These figures reflect simulated scheduling, not a wall-clock guarantee.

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

## Baseline at 348815a

The benchmark runs `CPU composite + QImage draw (256x256, 8 layers, 24 frames, 4x, 120 samples)` after five warmups.

### Reproduction

```sh
cmake --preset release
cmake --build --preset release --target sprix_benchmark --parallel 2
for i in 1 2 3 4 5; do ./build/release/sprix_benchmark || exit 1; done
```

Each process reports nearest-rank median (60th of 120 sorted samples) and p95 (114th of 120), rounded to two decimals. Summaries take the median of those rounded per-process outputs.

### Environment

The test machine ran `Linux 7.4.0-2-cachyos x86_64` on an `AMD Ryzen 7 4800H with Radeon Graphics`, using GCC `16.2.1`, Qt `6.12.1`, and the `schedutil` CPU scaling governor.

### Chronological five-run results

| Run | Median (ms) | p95 (ms) |
| --- | ---: | ---: |
| 1 | 6.67 | 7.22 |
| 2 | 6.60 | 7.10 |
| 3 | 6.41 | 6.85 |
| 4 | 6.42 | 6.92 |
| 5 | 6.42 | 6.81 |
| Median of 5 runs | 6.42 | 6.92 |

### Paired comparison

A same-session run compared fresh git archives of `a06cc34` (A) and `348815a` (B) built with Ninja, `Release`, and `-DBUILD_TESTING=ON`. Both builds used `-O3 -DNDEBUG -std=c++20 -mno-direct-extern-access`, and B also passed `-Wall -Wextra -Wpedantic -Wnon-virtual-dtor`. All times are in milliseconds (ms).

| Pair | Order | A median | B median | A p95 | B p95 |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | AB | 4.09 | 4.17 | 4.45 | 4.65 |
| 2 | BA | 4.16 | 4.16 | 4.56 | 4.47 |
| 3 | AB | 4.17 | 4.27 | 4.59 | 4.62 |
| 4 | BA | 4.89 | 4.52 | 5.38 | 4.90 |
| 5 | AB | 5.90 | 6.48 | 6.63 | 7.01 |
| 6 | BA | 6.62 | 6.41 | 7.12 | 6.93 |

Both commits drifted upward across the six pairs, with B higher in AB pairs (1, 3, and 5) and equal or lower in BA pairs (2, 4, and 6). These results show no consistent regression.
