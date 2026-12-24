# Product vision and roadmap

Sprixion helps pixel artists and game developers draw, animate and export game assets on Windows and Linux. Prioritize predictable pixel output, safe saves and responsive editing on modest hardware. Keep English and Turkish controls equivalent. A user should be able to edit offline and ship the result without a Sprixion runtime.

## Release goals

The [milestones](https://github.com/ibrahimardasen/sprixion/milestones) track scope. These are planning targets, with no fixed ship dates.

| Stage | User outcome | Exit evidence |
| --- | --- | --- |
| v0.1.0 (shipped) | Draw and animate layered sprites, save projects, export PNG and JSON | [Release](https://github.com/ibrahimardasen/sprixion/releases/tag/v0.1.0) |
| Engineering Foundation | Keep existing projects and behavior intact while introducing review and CI | Cross-platform checks, baseline, [architecture](../architecture/overview.md), tracked backlog |
| v0.1.1 | Trust undo, playback, locks, previews and tab switching | Regression tests, manual QA and unchanged v1 format |
| v0.2.0 | Edit linked cels, configure tools and navigate complex projects | Separate small refactors first, then linked editing, pixel comparisons and migration tests |
| v0.3.0 | Restore workspaces and recover interrupted work | Recovery drills and layout tests on both platforms |
| Later | Advanced drawing, tiles, hybrid animation and game workflows | Design review and measured prototypes before scheduling |

Longer term, keep frame-by-frame pixels editable alongside transform tracks, rigs, mesh deformation and nondestructive corrections. Investigate baked animations, collision shapes and event metadata. Target Godot, Unity and Unreal import workflows alongside engine-neutral exports. Validate one representative game project before claiming engine support.

## Feature brief

Before implementation, record the artist's task, current limitation, proposed behavior, exclusions, acceptance scenarios, affected modules, undo semantics, project compatibility, export behavior, performance risk and verification plan in an issue. Record consequential tradeoffs in a numbered decision under `docs/decisions/`.

### First design case — linked cels

An artist reuses the same drawing across frames, edits it once, then separates one frame for a variation.

- Ordinary duplicate frames must remain independent. Linking must be an explicit action with a visible timeline indicator.
- Edits propagate only to members of the group. Unlink preserves the current pixels. Deleting a member keeps other drawings intact.
- Undo and redo must restore both group membership and pixels. Save and reopen must preserve the links. Existing v1 projects must open without inferred links.
- Flattened PNG output must match the canvas without overlays. Rigging and tweening stay out of this change.
- Decide how to handle conflicting drawings and file versioning before implementing. Copy-on-write sharing alone cannot express linked edits.
