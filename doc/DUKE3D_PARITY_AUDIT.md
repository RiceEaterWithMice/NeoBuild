# Duke3D parity audit

Last updated: 2026-12-02

## Scope and reference sets

The repository contains three kinds of reference material:
- `screenshots/dukenukem3d-master.zip`: the Duke3D source reference archive.
- `screenshots/DUKE3D/DUKE3D.GRP`: the supplied shareware game data.
- `screenshots/BuildEngine_*.png`: captures of the current NeoBuild runtime.

The source release identifies itself as Duke Nukem 3D v1.5 (Atomic Edition).
The GRP is the v1.1 shareware data set. These must not be treated as the same
edition. Original `MENUES.C` uses the `VOLUMEALL` distinction to switch the
fourth main-menu entry: How to Order for shareware, Help for registered/full
editions. The original main menu has six entries in either edition:
New Game, Options, Load Game, Help/How to Order, Credits and Quit.

Source paths consulted for behavior and asset references include `MENUES.C`,
`GAME.C`, `GAMEDEF.C`, `ACTORS.C`, `PLAYER.C`, `PREMAP.C`,
`SECTOR.C`, `SOUNDS.C`, `SOUNDEFS.H` and `ANIMLIB.C`, along with the
shareware `DEFS.CON` and `USER.CON`. This is not clean-room development:
original source was read. No original C file, CON script, map, ART, sound or
music asset is included by this audit.

The ZIP was retrieved through the repository connector and its central
directory was parsed: 4,020,909 bytes and 426 entries. The uncompressed size
and CRC32 of the following archive entries match the corresponding public
v1.5 source-mirror files exactly:

| Archive entry | Uncompressed bytes | CRC32 |
| --- | ---: | --- |
| `README.TXT` | 10,691 | `92ee2101` |
| `GNU.TXT` | 14,882 | `504bd29d` |
| `source/MENUES.C` | 118,347 | `8688a2db` |
| `source/GAME.C` | 306,613 | `39af4177` |
| `source/GAMEDEF.C` | 92,658 | `a252ebb2` |
| `source/ACTORS.C` | 239,354 | `4cdf9217` |
| `source/PLAYER.C` | 139,111 | `367310fa` |
| `source/PREMAP.C` | 40,328 | `e8269299` |
| `source/SECTOR.C` | 97,593 | `b2ac3024` |
| `source/SOUNDS.C` | 16,046 | `0396edb7` |
| `source/DUKE3D.H` | 15,543 | `fbff1b5a` |
| `source/SOUNDEFS.H` | 36,534 | `3f3ac59f` |

This verifies the content identity of the key source and licensing files used
for the comparison. The archive's 426 entry names and metadata were inspected,
but every unrelated tool, object/library and audio-library entry was not
inflated or audited. No claim is made that every file in the archive is
relevant to the game module.

## Edition selection

| Area | Shareware | Registered / Atomic | Module behavior |
| --- | --- | --- | --- |
| Main menu item 4 | How to Order | Help | Edition-aware |
| Main menu order | Six original entries | Six original entries | Six entries |
| BIGHOLE title backdrop | Main menu | Main menu | Drawn in all editions |
| How to Order pages | ART 3270–3273 | Not used | Required only for shareware |
| Atomic logo movie | Not in shareware GRP | `LOGO.ANM` in VOLUMEALL path | Bounded ANM decoding, indexed playback and synthetic edition smoke tests; real-file validation pending |
| Plutonium Pak emblem | Missing in supplied shareware ART | Present in Atomic data | Optional by asset presence |

`DUKE3D.EDITION` accepts `auto`, `shareware`, `registered` and
`atomic`. Auto mode selects Atomic when `LOGO.ANM` or `E4L1.MAP` exists,
registered when Episode 2/3 maps exist, and shareware otherwise. Explicit
configuration takes precedence. This changes edition-specific presentation
and validation; it does not generate missing resources.

## Screenshot findings

| Capture | Observed discrepancy | Required follow-up |
| --- | --- | --- |
| `BuildEngine_1IWLMczsyY.png` | Main menu has seven entries, including an extra Continue Game action; the source menu has six. | Keep the source six-entry order and edition-specific Help/How to Order at item four. |
| `BuildEngine_A7VqCc7YjC.png` | Credits page is a NeoBuild project notice, not original Duke3D credits. | Recreate original credits sequence and layout from permitted game data. |
| `BuildEngine_B4vaNxV5kp.png` | Episode selector is a single generic Episode 1 option. | Match registered/Atomic volumes, shareware lockouts, bonus maps and custom-board behavior. |
| `BuildEngine_jGesvjHrH4.png` | Options expose only always-run, invert mouse and sensitivity, with a simplified layout. | Restore original control, audio, video and gameplay options and navigation. |
| `BuildEngine_pO6inKFEG4.png` | Help page is a custom key summary. | Match source Help content, page layout and navigation for registered/Atomic data. |
| `BuildEngine_O00aHcKFnW.png` | Footer input hints visibly overlap. | Match original footer placement and avoid duplicate prompts. |
| `BuildEngine_sbDt2A6JPx.png`, `BuildEngine_xcTlndLs5B.png` | Intro/title image is visibly corrupted/noisy. | Compare frame decode, ART composition, palettes, timing and scaling with the original runtime. |
| `BuildEngine_PM7MlreNs4.png`, `BuildEngine_a5pQ26V0iF.png`, `BuildEngine_d2YseXo3hH.png` | Gameplay has large black/void regions, incorrect surface/portal presentation, rough HUD/sprite composition and about 6.5–9 FPS in the captures. | Fix visibility, surfaces, masking, sky, sprite projection, HUD and per-frame allocations; compare matched camera positions. |

These are project runtime captures, not known-good original-executable
captures. They reveal defects but do not define exact expected pixels. A
pixel-level comparison needs captures from the reference executable at the
same map, position, camera, resolution and palette.

## Source-to-module matrix

| Original source area | Original responsibilities | Current module implementation | Parity |
| --- | --- | --- | --- |
| `MENUES.C` | Main/pause menus, Help/How to Order, saves, options, credits, cursor and menu animation | Main/in-game menus, Help/Credits ART pages, ten-row Options, seven-row Sounds submenu, persisted settings and Adult Mode password flow; content filtering and pixel-level rendering remain partial | Partial |
| `GAME.C` | Main loop, startup, title/logo sequence, map changes, intermission, demos and gameplay coordination | Module lifecycle, title ART/LOGO.ANM startup, engine-owned native single-player DMO read/write and an adapted 26 Hz player bridge; simulation parity remains partial | Partial |
| `GAMEDEF.C` | Original CON parser/runtime and game definitions | New bounded `DUKE3D.SCRIPT` event file | Not compatible |
| `ACTORS.C` | Full enemy/boss AI, animation, attacks, damage and reactions | Configurable starter AI and simplified projectile/damage rules | Major gap |
| `PLAYER.C` | Player physics, movement, weapons, inventory, damage and effects | Parts 1A–1E are merged: 30 Hz momentum and normal jump/fall; source-based ClipMove/PushMove parameters, shallow-water and sprite-bridge classification, portal/step/slope movement and wall sliding; native lotag-2 swimming, scuba/oxygen/drowning, jetpack ramp and crouch displacement; fall damage/quick-kill, living floor-sprite knockback, dead-player movement lock and respawn cleanup. This is a substantial player-movement baseline, but not full PLAYER.C parity. Floating-point collision (not exact Build fixed-point), wall-aligned sprite collision, full moving-sector carry/pushers, shared RNG call ordering, toilet-specific transporter behavior, landing/death audio and palette/animation, matched eye-height/runtime traces and DMO timing remain gaps. The ladder profile is a NeoBuild extension, not confirmed Atomic v1.5 behavior | Partial |
| `PREMAP.C` / `SECTOR.C` | Map setup, animated sectors, doors, switches, lifts, palettes and map behavior | Partial tag-driven interactions and world simulation | Major gap |
| `SOUNDS.C` / `SOUNDEFS.H` | Sound definitions, priorities, positional playback and voice management | Engine WAV/VOC decoder and priority mixer; Duke3D sound bank reads DEFS.CON/USER.CON definitions, applies pitch/priority/flag/distance metadata to numbered sounds and aliases, supports 3D panning/attenuation/occlusion, loop/ambient/player-voice/parental-lock rules, and routes actor, weapon and map-emitter events through managed voices. Standard MIDI remains on the engine FluidSynth path. Full trigger and edition parity still needs original-data validation. | Partial |
| `ANIMLIB.C` / `playanm` | ANM animation decoding and playback | Engine-owned BuildAnmPlayer: descriptor-driven bounded LPF/ANIM decoding with repeated page-header validation, RunSkipDump deltas, held/loop records, GRP/loose resource lookup, host-clock playback and indexed-palette presentation; all sixteen cycle records are preserved but not applied, matching original ANIMLIB/MENUES.C fixed-palette playback; synthetic tests only, real commercial asset unverified | Partial |
| Original HUD/status bar | Status bar, face, weapon hand frames, inventory, messages and view effects | Partial tile-backed HUD and simple idle/fire weapon view | Major gap |
| Original save/demo system | Native save/demo semantics and compatibility | Engine-owned native single-player DMO v27/v116 codec and Record/console playback integration; no `.D3D` replay remains. Multiplayer demos, external golden-fixture validation, deterministic simulation and original save compatibility remain unsupported | Partial |
| Multiplayer | Network sync, sessions, menus and player rules | No original-compatible multiplayer | Missing |
| BUILD renderer | Original visibility, wall bunches, portals, slopes, masking and sprite rules | OpenGL geometry/portal-scissor approximation | Not bit-exact |

## Required parity milestones

1. **Title and attract mode:** validate registered/Atomic `LOGO.ANM` with a
   genuine commercial data set; verify full timing, fades, palettes, sounds
   and skipping. Confirm the 45-second native-DMO menu attract feature as an
   intentional addition (the original v1.5 `which_demo` path is disabled).
2. **Menus:** match main/pause menus, Help/How to Order, original credits,
   options, save/load, menu cursors, sound cues, focus and screen transitions.
3. **CON runtime:** implement the original CON language features required by
   `GAME.CON`, `USER.CON`, actor definitions, events and map behavior.
   The current `DUKE3D.SCRIPT` format is not a compatibility layer.
4. **Gameplay:** extend the merged player-movement baseline only where source/reference comparisons show a specific remaining gap; then reproduce weapon timings, projectile collision, inventory effects, actor/boss AI, animations and complete damage/death presentation.
5. **World interactions:** reproduce original doors, lifts, moving sectors,
   switches, forcefields, breakables, transporters, secret/exit triggers and
   map-specific scripted behavior.
6. **Renderer:** compare wall/floor/ceiling UVs, slopes, panning, relative
   alignment, parallax, masking, translucency, mirrors, sprites, clipping,
   palette and shade behavior against the original renderer.
7. **HUD:** restore original status bar, face, hand animations, weapon frames,
   inventory, keys, messages, damage overlays and view effects.
8. **Audio/music:** the shared mixer, legacy sound-definition metadata, voice flags,
   priority stealing, core positional triggers and FluidSynth MIDI path are in place.
   Continue by comparing every map/CON sound trigger and voice transition against
   reference captures, then validate MIDI timbre and timing with the intended
   SoundFont/output configuration.
9. **Save/demo/multiplayer:** the engine owns the native v27/v116 single-player
   DMO reader/writer; the old `.D3D` replay has been removed. Original save
   compatibility, external demo fixtures, deterministic simulation and
   multiplayer/network rules remain open.
10. **Edition/data matrix:** run shareware v1.1, registered v1.3D and Atomic
    v1.5 with their own GRPs, map sets, sound definitions, palettes and assets.

## Dual licensing boundary

The original v1.5 game source release states the source is GPLv2 or later; the
original game data remains separately copyrighted. The source archive also
contains a BUILD editor source file whose header points to a separate
`BUILDLIC.TXT`; do not copy/adapt that code until its terms are found and
reviewed.

Keep the BuildEngine host and independently authored Duke3D module separate
from original game data. Do not copy original source, CON scripts or assets
into the game module. A proprietary/commercial dual license can cover only
code whose copyright holders have granted the project the necessary rights.
Existing GPL grants on original third-party code cannot be replaced by a
project license. This source consultation is not clean-room development;
retain that disclosure and get legal review before distribution.

## Verification gates for a 1:1 claim

- Run every original shareware, registered and Atomic map through the module.
- Compare title sequences, all menus, credits, options, HUD, weapons, actors,
  effects and representative gameplay views.
- Use deterministic input traces for movement, weapons, pickups, doors,
  switches, exits, deaths, inventory and major enemy/boss behaviors.
- Capture original and NeoBuild video/audio at matched resolution, timing,
  palette, map and input; compare frames and sound timelines.
- Add reproducible regression tests for every fixed discrepancy.
- Validate every platform/architecture CI job on the exact current head.
- Document unsupported editor, multiplayer, network and online features.

**Parity is not 1:1 yet.** This update corrects the edition-aware menu boundary
and adds an explicit edition selector. The renderer, gameplay, CON, audio,
Atomic intro, save/demo and multiplayer gaps remain open.


## Menu parity branch update — 2026-12-02

The feature branch `fix/duke3d-menu-parity` addresses the current captures in
`screenshots/ui/` and the matching original `MENUES.C` behavior:

- BIGHOLE is now drawn behind the main menu for shareware, registered and Atomic
  editions instead of leaving registered/Atomic menus on a black clear.
- If `DUKE3D.EPISODE` is not supplied, the menu discovers the stock episode
  start maps E1L1–E4L1 from loose files or the mounted GRP. It does not invent
  an episode when its start map is absent.
- The in-game menu uses the original seven-entry order and is drawn over the
  gameplay view with the Duke logo, rather than the generic pause panel/header.
- Help and Credits use the original full-screen ART pages; skill selection
  queues the four difficulty-specific Duke voice lines.
- Entering the in-game menu stops active sound effects as the original source
  does. Music is controlled separately.

The full ten-row Options menu and seven-row Sounds submenu are implemented.
Detail, Shadows, Screen Tilting, Screen Size, Brightness, Mouse Sensitivity,
Mouse Aiming Flip, Sound, Music, both volume controls, Duke Talk, Ambience,
Flip Stereo, Parental Lock and Record update real settings saved in DUKE3D.CFG.
The Parental Lock page reproduces Adult Mode / Enter Password with masked
19-character input, persistence and password-gated re-enabling. The content
filter still covers USER.CON sounds marked with the legacy lockout flag, not
every adult graphic, animation or scripted effect.

The engine owns the native v27/v116 single-player DMO reader/writer and
its 26 Hz timing service. Duke3D receives that service through
`BuildGameImports::demos`; the game module only adapts input bits and movement
to its player/weapon systems. The previous game-local DMO duplicate and the
NeoBuild-only `.D3D` event replay system have both been deleted. DMO playback
is not deterministic original-Build simulation and does not support multiplayer.

The title menu attempts DEMO1.DMO, DEMO2.DMO and DEMO3.DMO after 45 seconds
idle. This is an intentional animated-background feature; original v1.5 has
`which_demo = 0` and disables automatic attract playback. Registered/Atomic
LOGO.ANM is connected through the bounded decoder and indexed-image view path,
but only synthetic test fixtures are available. The exact registered asset
and pixel-identical renderer parity remain unverified.


## Follow-up verification correction — 2026-12-02

The earlier menu-parity progress note stated that a native Atomic Edition DMO writer/reader existed. During the source-parity follow-up, the actual current branch tree and replay implementation were rechecked. The inspected Duke3DReplaySystem writes a custom D3RP stream, and no BuildDemoSystem implementation was found in the tree or repository code search. The native DMO claim is therefore withdrawn until the corresponding engine-owned implementation can be located and validated. See DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md for the code/document discrepancy, supplied DMO header observations and source-layout notes.


## Native DMO follow-up — 2026-12-03

PR #23 now contains a distinct single-player native DMO codec and gameplay integration. See DUKE3D_DEMO_PARITY_2026-12-02.md for exact field layout and test coverage, and DUKE3D_SOURCE_PARITY_CHECKPOINT_2026-12-02.md for current commit/CI status. The three supplied version-zero sample files remain unresolved; v1.5 version 116 and VOLUMEONE version 27 are supported. Automatic attract playback is a user-requested behavior despite original v1.5 source disabling it. This remains an adapted demo playback layer, not a deterministic reimplementation of the original Build simulation.


## Engine-owned DMO consolidation and .D3D removal — 2026-12-03

The latest PR #23 commits moved the native codec from the temporary Duke3D
module implementation into `src/Engine/Systems/BuildDemoSystem.*`. The engine
owns its initialization/shutdown and exposes it to the game module. The old
`Duke3DReplaySystem` and its proprietary `.D3D` event format have been removed
from the module, tests and CMake. Native `.DMO` is now the only demo format.
See `DUKE3D_DEMO_PARITY_2026-12-02.md` for format and compatibility limits.

The parental-password transitions are centralized in `Duke3DSettings` and
covered by regression tests; wall-picture filtering/restoration is isolated in
`Duke3DParentalLockSystem` with direct tests for unlock and map reset. Full
adult-content censorship and pixel-identical renderer parity remain open.
Current CI must be checked on the exact latest PR head before validation or
merge; no local build/test result is claimed.
