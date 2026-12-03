# Duke3D menu parity follow-up — 2026-12-03

## Reference and edition handling

The implementation is compared against the Duke3D v1.5 Atomic source archive
in `screenshots/dukenukem3d-master.zip`, particularly MENUES.C, GAME.C and
SOUNDEFS.H, and the menu/gameplay captures under `screenshots/`. The supplied
gameplay GRP is v1.1 shareware data; registered/Atomic assets are not assumed
to exist merely because the edition was selected. `DUKE3D.EDITION` supports
`auto`, `shareware`, `registered` and `atomic`.

## Implemented menu behavior

- The title backdrop tiles BIGHOLE (tile 1141) behind the menu when available.
- The episode selector probes E1L1.MAP through E4L1.MAP and presents available
  original episodes when no explicit `DUKE3D.EPISODE` manifest is supplied.
- Main/pause menu navigation follows the source order, with Help/How to Order,
  credits, saves, options, title and quit behavior.
- Help and Credits use the original TEXTSTORY, F1HELP and credits ART pages.
- Skill choices select JIBBED_ACTOR6, BONUS_SPEECH1, DUKE_GETWEAPON2 and
  JIBBED_ACTOR5. Entering the in-game menu stops effects separately from music.
- Options contains the original ten rows and the Sounds submenu contains its
  original seven rows. Settings are connected to the player, renderer, audio
  and configuration systems.

## Parental Lock and recording

The Adult Mode / Enter Password flow now includes masked password entry,
validation, persistence, password challenge, unlock and password replacement.
Wrong/invalid input cannot unlock or overwrite the password. The original
interactive wall-picture tiles are substituted while locked and restored from
saved texture IDs on unlock; this does not yet censor every adult graphic,
animation or scripted effect.

Record uses native single-player `.DMO` exclusively. `BuildDemoSystem` is
owned and initialized by the engine and exposed to Duke3D through
`BuildGameImports::demos`. The old game-local DMO codec was deleted after
the equivalent engine subsystem was wired in. The custom `.D3D` input-event
replay class, commands, tests and CMake entries have also been removed. Use
`duke_dmo_record <name>`, `duke_dmo_play <name>` and
`duke_dmo_stop`; the Record row uses the same native format.

The service reads/writes single-player v27 shareware and v116 registered/
Atomic DMO streams. Game playback adapts recorded movement and action bits to
NeoBuild's current player and weapon simulation; it is not deterministic
original-Build gameplay replay. The title menu tries DEMO1.DMO, DEMO2.DMO and
DEMO3.DMO after 45 seconds of idle time. This attract behavior is intentional
for the menu background but differs from v1.5 source, where `which_demo` is
initialized to zero and automatic attract playback is disabled.

## Intro and LOGO.ANM

Shareware continues to use its DREALMS / BETASCREEN ART-card intro. Registered
and Atomic startup now tries `LOGO.ANM` through the bounded ANM decoder and
indexed-image renderer path. Animation advances at its declared frame rate;
key/mouse input skips it, and completion, absence or decode/view failure
continues through the DREALMS/title sequence. Synthetic registered and Atomic
smoke fixtures exercise the startup path. No commercial LOGO.ANM binary is
included, so timing, palette and visual parity against the real asset remain
unverified.

## Known parity gaps

Renderer detail, floor shadows, status-bar/viewport composition and camera
roll remain approximations rather than pixel-identical ports of Build. Adult
content filtering is partial. Gameplay physics, actors, CON compatibility,
world triggers, original save-game compatibility and multiplayer remain major
source-parity gaps. A true visual comparison still requires original-executable
captures matched by map, position, camera, palette and resolution.

## Verification

Regression coverage includes menu navigation, page cycling, settings and
password transitions, wall-texture restoration, DMO stream round trips and
synthetic ANM smoke fixtures. These are source-level assertions and synthetic
fixtures, not a substitute for testing the commercial data set. Run the full
Linux, Windows, macOS and BSD CI matrix on the exact latest PR head before
considering this work validated or ready to merge.
