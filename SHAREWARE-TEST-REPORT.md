# NeoBuild Duke3D shareware compatibility test

Date: 2026-12-02 (repository commit context)
Base source: `RiceEaterWithMice/NeoBuild`, shareware-data commit `71761e7f0c47be36caeddd0e1fab5d83902df486`
Test environment: Linux, GCC 14.2, CMake/Ninja, headless engine configuration (SDL2/OpenGL disabled)

## Changes made

- Made the Plutonium Pak badge (ART tile 2503) optional. The base Duke logo remains required.
- Made stock weapon-view tiles edition-aware. Missing default idle/fire frames disable only the affected visual slot; explicit invalid `DUKE3D.WEAPONS` entries remain errors. Weapon cycling skips disabled slots.
- Added stock sound discovery from `USER.CON` `definesound` entries when `DUKE3D.SOUNDS` is absent. The referenced VOCs are loaded into the normal engine audio service. Explicit manifests remain authoritative and strict.
- Added the original shareware Episode 1 MIDI mapping as the fallback when `DUKE3D.MUSIC` is absent. A map without a known track can start silently; explicit manifests remain strict.
- Fixed `duke3d_content_check` to verify decoded tile width, height, and pixel payload size, rather than relying only on ART metadata validity.
- Added shareware manifest examples and updated Duke3D data, music, progress, port-status, and rendering-investigation documentation.
- Added the `duke3d_shareware_module_smoke` CTest. It stages the repository GRP into a temporary directory and drives all six Episode 1 maps through the actual shared game module.

## Build and test commands

```sh
cmake -S src -B build-linux -G Ninja \
  -DBUILD_TESTING=ON \
  -DBUILD_ENGINE_BUILD_EDITOR=OFF \
  -DBUILD_ENGINE_BUILD_SAMPLE_GAME=OFF \
  -DBUILD_ENGINE_BUILD_KENBUILD_GAME=OFF \
  -DBUILD_ENGINE_BUILD_DUKE3D_GAME=ON \
  -DBUILD_ENGINE_ENABLE_SDL2=OFF \
  -DBUILD_ENGINE_ENABLE_OPENGL_RENDERER=OFF \
  -DBUILD_ENGINE_ENABLE_IMGUI=OFF
cmake --build build-linux --parallel 4
ctest --test-dir build-linux --output-on-failure
```

Result: **7/7 CTest tests passed**.

The host was also launched directly:

```sh
./bin/BuildEngine --game Games/Duke3D/game.json --headless --frames 4
```

Output confirmed `Loaded game module: Duke3D 2.2.0`.

## Actual shareware data validation

Data path: `screenshots/DUKE3D/DUKE3D.GRP` (10,442,980 bytes)

The content checker passed for every shareware map. The GRP mounted and the engine decoded 3,328 ART tiles. `TABLES.DAT`, `PALETTE.DAT`, and `LOOKUP.DAT` loaded; five alternate palettes were found. There were no invalid sprite-sector links and no missing/non-empty map or required module texture references.

| Map | Sectors | Walls | Sprites reported by content checker |
|---|---:|---:|---:|
| E1L1.MAP | 317 | 1,937 | 620 |
| E1L2.MAP | 278 | 1,757 | 834 |
| E1L3.MAP | 478 | 3,050 | 908 |
| E1L4.MAP | 557 | 3,437 | 1,177 |
| E1L5.MAP | 479 | 3,198 | 1,064 |
| E1L6.MAP | 339 | 1,915 | 731 |

`DUKE3D.SOUNDS` and `DUKE3D.MUSIC` are absent from the shareware GRP as expected. The content checker confirmed that the `USER.CON` VOC fallback and all six shareware MIDI fallback files are present.

The integration test then loaded the actual `Duke3DGame` shared module and started E1L1 through E1L6. All six passed. The runtime reported missing optional weapon ART frames for shrinker, devastator, freeze ray, and expander presentation, and continued rather than aborting. The test invokes the module's New Game flow, map loading, gameplay-system initialization, and map music selection.

## Limits

This is a real-data **headless** engine/module test, not a desktop rendering test. SDL2 and OpenGL were disabled because the environment did not provide their development/runtime setup. It does not validate texture appearance, sky/portal rendering, live device audio output, frame rate, or visual weapon/HUD alignment. Those still need a Windows desktop run or another SDL/OpenGL-enabled environment.

The test validates all six original shareware maps in the GRP, but does not prove full original Duke3D gameplay compatibility; the existing project port-status document still describes substantial gameplay and renderer gaps.
