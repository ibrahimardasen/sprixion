# Sprixion architecture

[main.cpp](../../src/main.cpp) starts the Qt application. [CMake](../../CMakeLists.txt) puts the document and sample builders in the Qt-free C++20 `core` library. The `editor` library links that model to Qt Widgets, SVG icons and libarchive. Even file I/O lives in `editor` because it uses Qt image, JSON and file APIs.

## Who owns an edit?

[Editor](../../src/editor.h) holds the active `Project` and moves inactive projects into tab storage. Each project has its own history, file path, caption and saved revision. Canvas and timeline refer to the active `History::current` state. Switching tabs stops playback, moves the project values, clears the selection and refits the canvas.

[State](../../src/document.h) contains a document, active frame and layer indices, and a revision. The following invariants matter when changing the model.

- `Document::layers` runs from bottom to top. Every frame has exactly one full-canvas cel per layer. Adding, removing or swapping layers must change the corresponding slots in **every** frame.
- Array positions determine drawing and playback order. Layer and frame IDs share one allocator and identify persisted cels independently of position.
- A cel stores straight-alpha `0xAARRGGBB` pixels in 32 × 32 tiles. Missing tiles read as zero. A changed pixel allocates a missing tile or copies a shared tile before writing. Callers must keep coordinates in bounds.
- Adding a frame inherits the source duration and tag and assigns a new ID. A duplicate shares tiles until edited. A blank frame gets empty cels. Resizing preserves the upper-left overlap.

## From pointer input to pixels

[Canvas](../../src/canvas.cpp) converts widget coordinates to document pixels, checks the selection and blocks painting on hidden or locked layers. The picker samples the composited image. Painting and bucket matching use the active cel.

The pen and eraser use [core stroke interpolation](../../src/document.cpp). The one-pixel pen can remove corner pixels in pixel-perfect mode, restoring their previous values from a pre-stroke cel. Lines, rectangles and ellipses use a temporary mask applied on finish. Exact contiguous fills without a selection use the core four-neighbor flood fill. The canvas handles tolerance, selections and noncontiguous fills.

The canvas calls `begin` before painting and `changed` after the gesture. [Editor](../../src/editor.cpp) wires these to a history checkpoint and a refresh of the title, timeline and preview. Editor commands using `change()` stop playback, checkpoint, mutate and refresh. Keep a single gesture within one undo step.

Editing controls stay enabled when the active layer is locked. Shared handlers reject layer deletion, horizontal flip, 180° rotation, non-empty selection clearing and canvas drawing before stopping playback, checkpointing history or mutating the document, showing `Locked layer` (`Katman kilitli`) in the status bar. Layer deletion checks the lock before the last-layer rule so a locked last layer still reports locked status and remains intact. Selection, color picking, panning, visibility, opacity, renaming, duplicating, reordering and unlocking remain available.

## Rendering and playback

`Document::composite` blends visible layers bottom to top using integer source-over arithmetic, scaling source alpha by layer opacity. [render()](../../src/files.cpp) evaluates every pixel into an ARGB32 image for the canvas, [preview](../../src/panels.cpp) and flattened exports. Brush marks recomposite affected pixels in the canvas image. Onion skins, grids and selection outlines are view overlays and stay out of exports.

The [timeline](../../src/timeline.cpp) displays frames, layers and tags. `Editor::showFrame` updates the active index and views, then arms a single-shot Qt timer for that frame's duration. Playback advances in order, wrapping when looping and stopping after the last frame otherwise. Tags are labels. Playback suppresses onion skins. Rendering runs on the UI thread, so expensive frames can lengthen the interval.

## Undo and resource limits

`History::checkpoint` snapshots the current state, clears redo and assigns a fresh revision. Undo and redo move states between deques, restoring indices and revisions. The editor compares the current revision with the saved revision to mark unsaved changes. Zoom, tool options and the selection rectangle live outside history.

At checkpoint time, history retains up to 128 past states under an estimated 128 MiB budget, always keeping the newest snapshot even if it exceeds the budget. The estimate counts shared tiles repeatedly and excludes some metadata. It does not bound process memory.

The [project format](project-format.md) specifies geometry and archive limits. Sparse tiles save working memory, but full renders still visit each pixel and project saves encode every cel. Sprite sheets wrap at 8,192 pixels of width and allow at most 67,108,864 pixels including padding. See the [foundation decisions](../decisions/0001-foundations.md) for tradeoffs.
