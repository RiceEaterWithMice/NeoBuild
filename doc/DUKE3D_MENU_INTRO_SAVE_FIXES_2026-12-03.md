# Duke3D menu, intro and save-load fixes — 2026-12-03

## Reference material inspected

- Read the current `doc/` project notes before making changes.
- Inspected `screenshots/build video 1.mp4` by extracting one frame per second and reviewing the frame contact sheet.
- Extracted the original `dukenukem3d-master.zip` source files used for comparison, including `MENUES.C`, `ANIMLIB.C`, `ANIMLIB.H`, `PREMAP.C`, `GAME.C` and the tile/sound definitions.

The supplied video shows the main-menu background, a black/empty Options page, the Load Game metal panel, and corrupted transition frames around the Atomic logo intro. In particular, one intro sample is almost black with scattered image pixels; later samples show damaged-looking title artwork.

## Original Duke3D behavior confirmed

- `logoanimsounds()` plays `FLY_BY` at animation loop frame 1 and `PIPEBOMB_EXPLODE` at frame 19.
- `playanm()` loops from 1 up to (but not including) `nRecords`. Its `ANIM_DrawFrame(i)` call draws record `i - 1`, so the final record is not presented as an ordinary frame.
- `ANIMLIB.C` reads palette channels as B, G, R, unused, converts them into RGB order, and `MENUES.C` shifts each channel right by two before passing it to the 6-bit game palette.
- The skill-selection screen uses the four full-screen `ORDERING` tiles starting at tile 3270. It is not a text list on a generic metal panel.
- Load/Save screens use `MENUSCREEN` plus `MENUBAR`. Other classic pages use the header bar over the live game view. The title-screen submenu now uses the metal panel as a fallback when no gameplay scene is available.

## Changes in this branch

- The main-menu tiled backdrop uses a cover scale and can extend beyond the original 320x200 layout, preventing uncovered window edges.
- Title-screen submenus use the metal panel when there is no active gameplay view. In-game menu pages remain overlays on the live view.
- Skill selection uses the matching original `ORDERING` tile.
- Atomic `LOGO.ANM` playback uses the six-bit palette format, omits the final loop-delta record, and plays the original frame-timed flyby and explosion cues.
- Save loading protects an active session with a temporary save before switching maps. A rejected load restores the previous map/state; a failed title-screen load clears the attempted map and remains on the menu.
- Temporary rollback saves are removed through the engine file-system service. A case-insensitive deletion test covers that API.

## Validation status

The reference-media extraction workflow completed successfully. GitHub build workflows for Linux, Windows, macOS and BSD are running against the current branch head. Runtime testing with the user's registered/Atomic game data is still required to confirm the ANM result in-game; CI alone cannot validate visual or audio output.

The temporary media-extraction workflow was used only to inspect the repository video/source archive and is removed from the final PR.
