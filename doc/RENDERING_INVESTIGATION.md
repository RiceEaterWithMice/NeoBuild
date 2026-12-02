# Rendering investigation — screenshots, root causes and remaining issues

Last updated: 2026-12-01

## 1. Screenshot inputs and visible symptoms

The latest PNG files in the repository's screenshots directory were inspected during the session:

- BuildEngine_1TmrzwyZr6.png
- BuildEngine_NGsmpDgR10.png
- BuildEngine_X2rGQwKTCH.png
- BuildEngine_ZgDnoAM2ct.png
- BuildEngine_aXnXhBiIQR.png
- BuildEngine_bYf1y0IYaL.png
- BuildEngine_gDZmt4PfIl.png
- BuildEngine_hla5Dg5haa.png
- BuildEngine_iWQdurqb3L.png
- BuildEngine_ihuFTZhfKj.png

Visible symptoms:
- sky/background is divided into repeated vertical strips or panels;
- wall textures stretch into long streaks and do not show expected texel detail;
- floor textures look much too dense or repeated at an incorrect scale;
- sprites appear to have suspicious scale or placement in some views;
- geometry around a raised platform and adjacent walls looks questionable.

The screenshot appearance alone could not identify the exact failing subsystem, so renderer, tile upload, map parsing, geometry, and portal visibility were inspected.

## 2. Texture upload path checked

Relevant function: BuildOpenGLRenderer::BindTile.

Observed behavior:
- ART tile pixels are stored column-major as x * height + y.
- The renderer converts tile pixels into row-major RGBA before calling glTexImage2D.
- Palette index 255 is uploaded as fully transparent.
- The texture uses GL_NEAREST minification/magnification and GL_REPEAT wrapping.
- The renderer invalidates its texture cache when the world resource revision changes.

This upload loop is consistent with the documented ART column-major storage model. It was not identified as the cause of the severe wall streaks in the screenshots.

## 3. Confirmed wall UV error

Relevant function: BuildOpenGLRenderer::DrawWallSpan.

The function calculates:
- U start from wall X panning;
- U end from wall length, X repeat and tile width;
- V scale from Y repeat and tile height;
- top/bottom V from wall heights, reference heights, and Y panning.

These calculations already produce normalized OpenGL texture coordinates. However, the final draw used to divide U by tile width and V by tile height a second time.

The fix in PR #6 submits u0, u1, vTop1, vTop2, vBottom1, and vBottom2 directly.

This is a concrete, source-confirmed defect, not just a visual guess.

## 4. Confirmed floor/ceiling UV scale error

Relevant function: BuildOpenGLRenderer::DrawSectorSurface.

Before the fix, both the GLU tessellation path and the fallback triangulation path assigned texture coordinates from:
- point.x / 16.0 + xPan / 256.0;
- point.y / 16.0 + yPan / 256.0.

The OpenGL textures are uploaded at their actual ART dimensions and are addressed with normalized UVs. The map coordinate values therefore need normalization using the selected tile's real dimensions.

PR #6 now obtains the tile dimensions and applies:
- U scale = 1 / (16 * tileWidth);
- V scale = 1 / (16 * tileHeight).

The same scales are used by both paths. This also works for non-square ART tiles.

The exact mapping origin, relative-alignment flags, sector rotation, flip behavior, and slope behavior are still not a full reproduction of original BUILD surface mapping. Those features should be compared separately after the general scale error is removed.

## 5. Confirmed Duke3D parallax layout error

Relevant code: Duke3DGame::LoadStartingMap and BuildOpenGLRenderer::DrawParallaxSky.

The world holds:
- parallaxTileOffsets;
- parallaxTileBits;
- parallaxYScale;
- parallaxYOffset.

The Duke3D setup originally set parallaxTileBits = 8, meaning a 256-slot sky layout, and left all tile offsets at zero.

Duke3D's source defines and uses known backdrop identifiers:
- 78 CLOUDYOCEAN;
- 80 MOONSKY1;
- 84 BIGORBIT1;
- 89 LA.

The original sky setup uses an eight-slot arrangement and defines distinct offset mappings for Moon, Big Orbit, and LA; Cloudy Ocean uses the full 65536 scale. The default backdrop vertical scale is 32768, and LA uses 16384 + 1024 = 17408.

PR #6 now:
- sets the eight-slot sky bit count (3);
- clears offsets before configuring a map;
- detects a recognized backdrop tile in parallax ceiling sectors, then checks floor sectors if necessary;
- configures the special offsets and vertical scales for the known backdrop types;
- selects a visible parallax sector if the camera sector itself has none.

This is a Duke3D-specific setup. A future engine-general design should expose the parallax sky configuration to each game module instead of embedding game-specific tile IDs in the shared renderer.

## 6. Map and geometry inspection

Files inspected:
- src/Engine/Assets/BuildMapManager.cpp
- src/Engine/Geometry/BuildGeometry.cpp
- src/Engine/Geometry/BuildPortalVisibility.cpp
- src/Engine/Core/BuildWorld.h

The BUILD v7 map reader was checked for:
- version and header fields;
- sector record fields;
- wall X/Y coordinates and point2 indices;
- next-wall and next-sector links;
- sprite record fields;
- the padding byte after clip distance in the 44-byte v7 sprite record;
- complete stream consumption;
- sector wall ownership and closed contours;
- portal wall-pair reciprocity;
- camera start-sector validation.

No specific map record offset or coordinate scale defect was confirmed during this pass.

Geometry code also implements:
- point-in-sector checks;
- sector lookup;
- floor and ceiling Z queries;
- sloped surface queries;
- portal traversal and visibility intervals.

The absence of a confirmed parser bug does not establish that sector drawing is correct. The renderer's polygon filling, texture orientation, surface mapping, portal clips, and sprite projection remain candidates.

## 7. Known sector triangulation limitation

Relevant code: BuildGLCollectSectorContours, BuildGLTriangulate, and DrawSectorSurface.

When GLU is available, the renderer uses GLU tessellation with an odd winding rule and combine callback to handle multiple contours/holes.

Without GLU, the current fallback chooses only the largest contour and ear-clips it. The source comments explicitly acknowledge that nested holes require the GLU-enabled backend. A sector with inner contours can therefore be rendered incorrectly by the fallback.

This is a concrete geometry limitation. CI configuration logs should be checked to know whether a particular build used GLU.

## 8. PR #6 implementation state

PR:
https://github.com/RiceEaterWithMice/NeoBuild/pull/6

Branch:
fix/duke3d-renderer-textures-and-sky

Head:
ea25f088a65aaa3e285d41cb87f2439d68846331

Files changed:
- src/Engine/Renderer/BuildOpenGLRenderer.cpp
- src/Games/Duke3D/Duke3DGame.cpp

All four Windows Debug/Release x86/x64 build-and-test configurations passed in:
https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46753238353

PR #6 was still open and unmerged at the time this archive was created.

## 9. Runtime validation protocol

Use the same original Duke3D assets and maps before/after the patch. Keep resolution, FOV, camera position, angle, and horizon consistent.

Capture at least:
1. one room with long textured walls and a visible floor/ceiling;
2. one room with upper/lower portal wall bands and a masked wall;
3. one map with a known parallax sky backdrop (Moon, Big Orbit, LA, or Cloudy Ocean);
4. a view containing wall-aligned, floor-aligned, and billboard sprites;
5. a room with a raised platform, sloped surface, or inner sector contour if available.

For each scene, examine:
- texture repetition count and orientation;
- pan alignment at wall endpoints;
- floor/ceiling pattern size and direction;
- wall/floor/ceiling seam alignment;
- sky panel order, width, and vertical alignment;
- visibility and clipping through doorways;
- sprite anchor, height, orientation, and depth.

Do not infer success from a successful compile. Keep screenshots and exact map names with each report.

## 10. Architectural follow-up

The current renderer is not the original BUILD VSP/most-buffer/wall-bunch rendering algorithm. If the remaining visual gap is broad rather than a small set of UV or flag errors, the next major milestone should be a deliberate rendering architecture decision:
- either continue closing compatibility gaps in the current OpenGL geometry renderer;
- or implement a more faithful BUILD visibility and wall-bunch drawing pipeline behind the renderer interface.

Keep the engine's rendering interface independent from Duke3D. Game-specific sky layout and tile identifiers belong in game configuration or game module data, not shared rendering code.


## 11. Gameplay performance and the 4 FPS captures

The latest screenshots show a state-specific performance drop: the gameplay captures report 4.0 FPS and 250 ms/frame, while the menu/options/help screenshots are around 48–50 FPS. This points to the in-game scene path rather than the SDL menu/present loop.

Three avoidable costs were found in the current main-branch source:

1. **Parallax sky submission.** DrawParallaxSky emitted one immediate-mode GL_QUADS begin/end pair for every horizontal screen column. At 1280 pixels wide that is 1280 separate batches for the sky. The follow-up keeps a batch open while consecutive columns use the same sky tile, closing only when the tile changes.
2. **Portal interval insertion.** AddInterval copied the existing interval vector, appended one interval, sorted the entire vector, built a second merged vector, and compared the two vectors to detect changes. This happens inside per-column portal traversal. The new code merges into the sorted vector directly and returns false when an existing interval already covers the requested opening.
3. **Per-frame storage churn.** Scan cleared and resized the complete sector-state and scissor arrays every frame. That discarded the per-column interval vector capacities. The new implementation reuses sector, column, interval, and scissor-list storage. Scissor rectangle construction also no longer creates a map and set for each column; it merges the already sorted active/current interval lists.

These are definite reductions in CPU work and GL submission count. The exact FPS gain still requires running a representative map on the target machine.

## 12. Camera horizon and vertical look

The previous ConfigureCamera applied a rotation about the global X axis after yaw and after translating the camera. That is not a local camera pitch and can skew the view when the camera is turned. The follow-up removes that rotation and shifts the projection frustum's vertical center according to BuildCamera::horizon.

The portal projector and parallax sky already use the same horizon value as a screen-space vertical offset, so the off-axis frustum keeps those systems aligned. Mouse Y input already updates camera.horizon in Duke3DPlayerController::UpdateLook; this change makes the renderer honor that value without rolling the world around a fixed axis.

## 13. HUD assets are required

The temporary text-only status fallback was removed. The Duke3D module now requires its menu/HUD ART tiles, including the status bar, number set, inventory icons, keycard, crosshair, menu artwork, and weapon idle/fire frames. The tile set is validated before play; a missing or invalid tile is fatal rather than silently skipped or replaced with text. This makes the module's asset dependency explicit, but does not claim that the current HUD layout is pixel-perfect.

## 14. Map music wiring

The game loop and game flow were inspected before treating the map as paused. BuildApplication calls the game fixed-update/update paths, StartMap initializes the player/actors/weapons/scripts/world systems, and Duke3DGameFlow::Reset sets its state to Playing. No source path was found that automatically paused these systems after map startup.

A different gap was confirmed in audio: Duke3DSoundBank loaded effects, but the Duke3D game module did not call BuildAudio::Music().Play for a level. The follow-up adds required DUKE3D.SOUNDS and DUKE3D.MUSIC manifests. Every declared WAV and MIDI path is checked at initialization, required sound aliases are verified, and a map without a track fails to start. Playback is tied to map start, pause, resume, and return to the main menu. The format is described in DUKE3D_MUSIC.md. No track mapping was inferred from screenshots.


## 15. Strict missing-asset behavior

The follow-up removes the Duke3D module's silent asset substitutions and missing-art skips:

- TABLES.DAT, PALETTE.DAT, LOOKUP.DAT, TILES000.ART, DUKE3D.SOUNDS and DUKE3D.MUSIC are required at module startup.
- Sound aliases and their WAV files are loaded and verified before the main menu opens. No generic weapon-fire alias substitutes for a missing specific sound.
- Every MIDI path declared by DUKE3D.MUSIC is checked before the game opens; the map being started must have a corresponding entry.
- The main-menu, HUD and weapon presentation tiles are validated before play.
- Map wall, sector and sprite ART references are validated immediately after map load. A missing texture prevents the map from starting.
- Menu/HUD draw helpers now treat missing required tiles as fatal instead of silently omitting those elements. The temporary text HUD fallback has been removed.

DUKE3D.GRP itself is still optional because the engine supports loose-file data directories. Missing a particular required file is fatal regardless of whether the user supplies a GRP or loose files. Optional game-rule configuration files remain optional; they are configuration overrides, not substitute artwork/audio.


## 16. Shareware data validation — 2026-12-02

The committed shareware data is now used by a real-data module integration test; the older screenshot captures are not used as current visual validation evidence. The test stages `screenshots/DUKE3D/DUKE3D.GRP` in a temporary data directory and starts E1L1 through E1L6 through the actual `Duke3DGame` module.

Edition-specific differences handled by the module:
- The Plutonium Pak menu badge (tile 2503) is optional.
- Missing default weapon idle/fire frames disable only the affected weapon presentation; weapon cycling skips unavailable entries. Explicit invalid `DUKE3D.WEAPONS` overrides remain errors.
- When `DUKE3D.SOUNDS` is absent, core aliases are discovered from `USER.CON` and their original VOC files are loaded.
- When `DUKE3D.MUSIC` is absent, the documented shareware Episode 1 MIDI mapping is used when the files are present. Unknown maps can start silently.
- The content checker validates the decoded image dimensions and pixel count, not only ART metadata flags.

Linux headless validation on the updated source completed with 7/7 CTest tests passing. The content checker passed all six shareware maps; the six-map integration test started all of them with the actual game module, and the headless host loaded the module. This does not validate OpenGL rendering, live sound output, or runtime performance. A desktop SDL/OpenGL run remains necessary for visual and performance sign-off.
