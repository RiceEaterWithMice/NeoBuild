# Duke3D menu parity follow-up — 2026-12-02

## Reference and observed defects

This change was compared against the v1.5 source archive in
`screenshots/dukenukem3d-master.zip`, particularly `MENUES.C`,
`GAME.C` and `SOUNDEFS.H`, plus the six current captures in
`screenshots/ui/`. The source archive identifies itself as the Atomic Edition;
the supplied gameplay GRP is the v1.1 shareware data set. Edition-specific
assets must therefore be checked at runtime.

## Corrections in this branch

- **Title backdrop:** `GAME.C:drawbackground()` tiles BIGHOLE (1141) behind
  the menu independently of edition. The current module previously drew it
  only for shareware. The branch now draws it for all editions, with the
  menu panel as a fallback when the tile is absent.
- **Episode list:** the optional `DUKE3D.EPISODE` manifest remains authoritative.
  When it is absent or provides no episode entries, the game probes E1L1.MAP,
  E2L1.MAP, E3L1.MAP and E4L1.MAP and offers only the original episodes whose
  start maps are present. This avoids assuming that an Atomic data set is
  complete merely because edition detection found `LOGO.ANM`.
- **Pause menu:** the source in-game menu has New Game, Save Game, Load Game,
  Options, Help/How to Order, Quit to Title and Quit Game. Resume is performed
  by leaving the menu (Escape/P), not by a list item. The screen remains the
  current gameplay view with the Duke logo/menu text; no MENUSCREEN panel or
  generic pause heading plaque is drawn.
- **Help and Credits:** Help cycles the original `TEXTSTORY` and `F1HELP`
  art tiles (3280 and 2445). Credits cycles original full-screen art tiles
  2504–2506. These replace the project's custom key-summary and credit notice.
- **Skill voices:** the four skill choices map to JIBBED_ACTOR6, BONUS_SPEECH1,
  DUKE_GETWEAPON2 and JIBBED_ACTOR5 respectively. They are loaded through the
  existing optional sound-alias path and are not replaced by the generic
  selection-confirm sound.
- **Pause audio:** entering the in-game menu stops active sound-effect voices
  through `BuildAudio::StopAll()`, and pauses music separately. This matches
  the original menu-entry use of `FX_StopAllSounds()`.

## Options and Sounds implementation

The full ten-row Options menu is wired to settings and persisted in DUKE3D.CFG:
Detail, Shadows, Screen Tilting, Screen Size, Brightness, Mouse Sensitivity,
Mouse Aiming Flip, Sounds, Parental Lock and Record. Its Sounds submenu
contains Sound, Music, Sound Volume, Music Volume, Duke Talk, Ambience and
Flip Stereo. Sliders use the original tile-based bar artwork and Left/Right
input. Screen size changes the centered 3D viewport; brightness updates
palette brightness; detail changes texture filtering; shadows controls floor
shadow rendering; and tilting applies camera roll while strafing.

The Parental Lock switch filters USER.CON sounds marked with the legacy
lockout flag but does not reproduce the original password challenge. Record
uses the module's .D3D format and cannot produce original Duke3D .DMO files.
The renderer effects are functional approximations: texture filtering,
sprite-floor shadows, viewport scaling and camera roll are not pixel-exact
ports of the original Build renderer.

## Attract demo status

The title background correction fixes the black void, but this branch does not
add native original-demo playback. The consulted v1.5 source sets
`which_demo = 0` and includes a comment that playback was disabled after
demo playback crashed on the maintainer's Windows XP machine. The module's
current `.D3D` replay system is a separate input-event format and cannot play
stock `.DMO` files. Native attract-demo decoding and deterministic playback
remain a separate follow-up rather than silently treating the formats as
compatible. The registered/Atomic `LOGO.ANM` startup movie is also still
missing; those editions now skip the shareware-only ART intro instead of
showing the wrong title animation.

## Verification

Regression assertions were added for four-episode menu navigation, Help and
Credits page cycling, the selected difficulty voice event, and the original
in-game menu ordering. The changes were committed without waiting for CI; no
local build or runtime capture was performed in this session. Run
`duke3d_gameplay_tests` and then test shareware, registered and Atomic data
sets with audio enabled before declaring this menu work complete.
