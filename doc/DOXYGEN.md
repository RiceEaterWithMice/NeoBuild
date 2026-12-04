# NeoBuild API documentation

This page is the starting point for the generated C++ API reference. The reference is built from the first-party engine, editor, game modules, examples and tests.

## Generate the website

The documentation target is optional, so normal engine builds do not need Doxygen or the theme files.

Install Doxygen 1.10 or newer, then run these commands from the repository root:

```sh
cmake -S src -B build/docs -DBUILD_ENGINE_BUILD_DOCUMENTATION=ON
cmake --build build/docs --target docs
```

CMake downloads the pinned Doxygen Awesome stylesheet when the option is enabled. The generated site is written to `build/docs/doxygen/html/index.html`.

## What is included

The API reference reads the first-party code under:

- `src/Engine` — shared engine services and the host/runtime boundary.
- `src/Editor` — map editor and its user interface.
- `src/Games` — Duke3D, KenBuild and sample game modules.
- `src/Examples` — small examples and the game-module template.
- `src/Tests` — engine and game regression tests.
- `src/TODO` — parked code kept in the repository but not built as part of the active engine.

Vendored code under `src/ThirdParty` and game data folders are excluded. Their own licenses and upstream documentation remain the source of truth.

## Writing source comments

Use Doxygen's Javadoc-style blocks for files, types and functions. Keep the explanation in plain English and describe why the code exists or what a caller should expect.

```cpp
/**
 * @file MapLoader.h
 * @brief Loads a map and places its data in the shared world.
 */

/**
 * @brief Reads a map from the supplied file.
 *
 * @param path File path to read.
 * @param error Receives a readable explanation if the load fails.
 * @return true when the map was loaded; otherwise false.
 */
bool LoadMap(const std::string &path, std::string *error = nullptr);
```

Document parameters and return values when their meaning is not obvious from the declaration. Avoid comments that repeat each line of code. For tricky calculations, explain the reason for the calculation or the behavior it must preserve.

## Website appearance

The generated site uses [Doxygen Awesome](https://github.com/jothepro/doxygen-awesome-css) with a NeoBuild stylesheet that gives the pages a Material-inspired layout, colors and spacing. The theme's light/dark control lets readers switch modes. The stylesheet is pinned to the MIT-licensed `v2.5.0` release.
