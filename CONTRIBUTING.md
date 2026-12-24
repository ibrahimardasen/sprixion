# Contributing to Sprixion

Sprixion is a C++20 and Qt 6 Widgets pixel art editor for Windows and Linux. Thank you for contributing!

## Workflow

1. Open or pick an issue with clear, verifiable **acceptance criteria**.
2. Branch from `main` using `type/issue-short-name` (for example, `feat/42-palette-sort`, `fix/57-layer-undo`, `docs/61-build-notes`).
3. Use **Conventional Commits** (`feat:`, `fix:`, `refactor:`, `perf:`, `test:`, `docs:`, `chore:`).
4. Merge all changes into `main` via Pull Request.

## Build and Test

Install a C++20 compiler, CMake 3.22+, Ninja, Qt 6.4+ (Widgets, Svg, Test), and `libarchive` development files.

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

See [Build from source](README.md#build-from-source) for Windows setup and the IDE compilation database.

## Compiler warnings

All six project targets (`core`, `editor`, `Sprixion`, `checks`, `saveguard_test`, and `sprix_benchmark`) enable warnings privately with no `-Werror` and no suppressions.

- MSVC and `clang-cl` use `/W4`.
- GCC, Clang, and AppleClang use `-Wall -Wextra -Wpedantic -Wnon-virtual-dtor`.

The opt-in `SPRIXION_STRICT_WARNINGS` option defaults to `OFF` and adds `-Wshadow -Wconversion` on GNU-like compilers only to keep existing diagnostics out of the default build.

Enable strict warnings in the `release` preset.

```sh
cmake --preset release -DSPRIXION_STRICT_WARNINGS=ON
cmake --build --preset release
```

Disable strict warnings in the `release` preset.

```sh
cmake --preset release -DSPRIXION_STRICT_WARNINGS=OFF
cmake --build --preset release
```

The value persists in the CMake cache for the `release` preset until you pass `-DSPRIXION_STRICT_WARNINGS=OFF` or remove its build directory.

## Coding Conventions

- Keep the C++20 `core` library independent of Qt. Place UI code in the Qt 6 Widgets `editor` target.
- Use 2-space indentation, same-line opening braces, `#pragma once`, `spr` namespace, `PascalCase` types, `lowerCamelCase` functions/variables, and lowercase filenames.
- Provide both English and Turkish strings for all user-facing UI text using `tr2("English", "Türkçe")`.

## Testing and `.sprixion` Compatibility

- Add or update automated tests in `tests/` for new behavior and bug fixes, and verify `ctest --preset release` passes.
- For any change affecting persistence or `.sprixion` files, complete the following checks.
  - Verify save/load round-trips.
  - Ensure existing `.sprixion` files remain loadable, or explicitly document any format/migration impact in the PR.
  - Run persistence and interrupted-save tests where supported.

## Review and merge

Keep each PR focused on one behavior or refactor. Run clang-format on edited C++ lines and, on Linux, analyze all sources and tests with `CXX=clang++ cmake --preset release -B build/tidy && clang-tidy -p build/tidy src/*.cpp tests/*.cpp`. CI uses LLVM 18. Avoid unrelated formatting.

The maintainer checks scope, independent review findings, test evidence, compatibility and relevant screenshots before merging. Resolve discussions and wait for all required checks. Mark inapplicable checks explicitly. Update the [changelog](CHANGELOG.md) for user-visible changes and follow the [testing guide](docs/development/testing.md).
