# 0001. Sprixion foundations

**Status** — Implemented. This retrospective describes the current code and its consequences. It makes no claims about earlier proposals or deliberations.

## Context

A drawing gesture changes a small part of one cel. Undo, frame duplication and tab switching must preserve much larger amounts of state. Saving must preserve the editable layers and animation timing even when they are invisible in the rendered frame.

## Decisions and consequences

### Keep the model in C++20

[CMake](../../CMakeLists.txt) requires C++20 without compiler extensions. The core uses standard containers, value types and smart pointers. For example, `Point` uses defaulted equality. Pixel operations and history can run without a Qt application. Contributors need a C++20 toolchain, and configuring the whole project still requires Qt and libarchive. Keep Qt conversions at the editor boundary when adding model operations.

### Use Qt Widgets for the workspace

[Editor](../../src/editor.cpp) coordinates widgets, callbacks and a playback timer. Custom canvas and timeline widgets use Qt painting alongside standard controls. This gives the workspace one event loop and lets multiple views share the active state. Full-frame rendering and synchronous I/O also occupy that loop. Measure responsiveness on large projects before adding more work to each refresh. Any background render would need a stable input snapshot and a way to discard stale results.

### Share 32 × 32 tiles on copy

[Cel and History](../../src/document.cpp) let duplicated frames and undo snapshots share unchanged pixels. A write to a shared tile copies 4 KiB of pixel data even for a single changed pixel. Snapshotting still copies the tile pointer arrays and document metadata. History eviction counts shared tiles repeatedly, so dense projects can have fewer undo steps than their physical memory use suggests. Preserve isolation between copies and revisit both history accounting and the file size checks if tile geometry changes.

### Store editable projects as ZIP with JSON and PNG

[Project I/O](../../src/files.cpp) uses libarchive for the container and Qt for metadata, images and staged file replacement. IDs link the manifest to individually decodable cels. The archive preserves hidden pixels and per-frame timing independently of the composite. Every save rewrites the archive, including empty cels, and loading holds both the archive and unpacked entries in memory. The [v1 reader](../architecture/project-format.md) bounds both and rejects additional entries.

For format changes, test old files and save/load round trips. Preserve the write-failure guarantee checked by [saveguard.cpp](../../tests/saveguard.cpp). The independent PNG and JSON commits for sprite sheet exports cannot provide the same single-file guarantee.
