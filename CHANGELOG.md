# Changelog

## [0.1.1](https://github.com/ibrahimardasen/sprixion/releases/tag/v0.1.1)

- Preserved redo history and saved state when strokes make no pixel changes (#2).
- Compensated animation playback scheduling for frame render time (#3).
- Enforced locked layer checks across drawing, clearing selected pixels, flip, rotate and layer deletion actions while reporting locked status (#4).
- Preserved zoom, pan and selection independently per document tab (#5).
- Preserved dragged preview panel positions across window resizes and language changes (#6).
- Clarified flip and rotate labels in menus and the tool rail to show they affect the active cel (#7).
- Matched mirrored shape previews to committed pixels (#8).
- Added development presets, automated pull request checks and engineering guides.
- Kept the Sprixion project file format unchanged and compatible with v0.1.0 projects.

## [0.1.0](https://github.com/ibrahimardasen/sprixion/releases/tag/v0.1.0)

- Introduced layered pixel drawing, frame animation, onion skinning and project tabs.
- Added editable Sprixion projects, PNG import and PNG sprite sheets with JSON metadata.
- Shipped English and Turkish interfaces for Windows x64 and Linux x86-64.
