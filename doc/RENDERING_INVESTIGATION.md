# Rendering investigation — screenshots, root causes and remaining issues

Last updated: 2026-12-01

## 1. Screenshot inputs and visible symptoms

The latest PNG files in the repository's screenshots directory were inspected during the session:

- BuildEngine_WTMNETVWEM.png
- BuildEngine_cKtwtoiAtQ.png
- BuildEngine_ngOfDE6V6I.png
- BuildEngine_v2sNf555Oy.png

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
