# Sprixion project format v1

A `.sprixion` file is a ZIP containing one UTF-8 `document.json` and one full-size PNG per frame/layer pair, including blank, hidden and locked cels. [save() and load()](../../src/files.cpp) define the format. A sprite sheet's JSON sidecar describes flattened export regions and cannot reopen the editable project.

## Minimal example

This manifest needs exactly one additional ZIP entry, `cells/2-1.png`, a 32 × 32 PNG.

```json
{
  "version": 1,
  "nextId": 3,
  "width": 32,
  "height": 32,
  "layers": [
    {"id": 1, "name": "Base", "visible": true, "locked": false, "opacity": 255}
  ],
  "frames": [
    {"id": 2, "tag": "", "ms": 120}
  ]
}
```

## Manifest

Writers emit every field below. Numeric fields use integer JSON numbers. String length checks count Qt UTF-16 code units. Ranges include both endpoints.

| Field | Type and reader constraints |
| --- | --- |
| `version` | Integer equal to 1 |
| `width`, `height` | Integers from 1 to 2,048 pixels each |
| `layers` | Array of 1–128 layer objects, bottom to top |
| `frames` | Array of 1–512 frame objects, in playback order |
| `layers[].id`, `frames[].id` | Integers from 1 to 999,999,999, unique across both arrays |
| `nextId` | Integer greater than all IDs and below 1,000,000,000 |
| `layers[].name` | String of at most 256 code units |
| `layers[].visible` | Boolean |
| `layers[].locked` | Boolean, defaults to false |
| `layers[].opacity` | Integer from 0 to 255 |
| `frames[].tag` | String of at most 80 code units, defaults to the empty string |
| `frames[].ms` | Integer from 10 to 60,000 milliseconds |

The strict `nextId` rule makes 999,999,998 the largest usable object ID. If `nextId` is absent or cannot convert to a Qt integer, the loader uses `max(3, largest ID + 1)` and still checks the bound. Missing or mistyped `locked` and `tag` values use their defaults.

[fits()](../../src/files.cpp) also requires the following limit, counting even unallocated tile slots.

```text
ceil(width / 32) × ceil(height / 32) × frame count × layer count ≤ 65,536
```

## Archive checks

- Use exact paths `cells/<frame-id>-<layer-id>.png` with decimal IDs, independent of array indices. Entry order is immaterial. Omit directory entries.
- Only named regular files with unique paths are accepted. The archive must contain exactly the manifest and expected cels. Missing, duplicate or additional entries fail loading.
- The ZIP file and the sum of uncompressed entry sizes each have a 384 MiB limit. Each of at most 65,537 entries must contain 1 byte to 24 MiB, including the manifest. These limits apply to PNG file bytes before image decoding.
- The reader checks entry lengths and archive completion. It explicitly requests PNG decoding and checks the reported and decoded dimensions against the manifest. It converts pixels to straight-alpha ARGB32. Layer opacity and visibility apply at compositing time.

## Compatibility and saving

Only version 1 loads. Unknown JSON fields are ignored and disappear on resave. Extra ZIP entries are rejected. A change requiring new entries or different pixel semantics needs an explicit compatibility plan. History, active indices and view settings are outside the format.

The writer checks geometry with `fits()`, closes the ZIP and flushes the staged `QSaveFile` before committing. It does not repeat every loader check. Keep generated metadata within reader bounds and verify round trips in [checks.cpp](../../tests/checks.cpp). The Linux [interrupted save test](../../tests/saveguard.cpp) checks that a failed write leaves the prior archive readable and byte-identical.
