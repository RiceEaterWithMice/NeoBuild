# KenBuild source attribution and port scope

KenBuild is Ken Silverman's BUILD-engine example game. This module is an
independently authored C++ port of a deliberately limited gameplay slice,
using the original game's source and data conventions as behavioral references.

Reference source consulted:

- Ken Silverman's KenBuild source archive: https://advsys.net/ken/buildsrc/kenbuild.zip
- Jonathon Fowler's maintained JFBuild copy of `kenbuild/src/game.c` and
  `kenbuild/src/names.h`: https://github.com/jonof/jfbuild/tree/master/kenbuild/src

The JFBuild source identifies itself as modified from Ken Silverman's original
release and refers to `BUILDLIC.TXT` for the applicable license. This project
does not copy the JFBuild game implementation wholesale. Preserve and review
Ken Silverman's original `BUILDLIC.TXT` when using original KenBuild source or
data. This package intentionally includes no original maps, ART archives, GRP
archives, sounds, or other game data.

Implemented from source behavior and conventions:

- Original default board/resource startup conventions (`nukeland.map`,
  `stuff.dat`, `tiles000.art`, optional palette/tables and voxel files).
- Player start sprite conventions: tile 120, status 8, cstat 1+256,
  clip distance 32, repeats 64, owner 4096.
- Arrow-key movement acceleration, right-control strafe, shift run, A/Z
  movement, page-key horizon adjustment, 280 Hz / 3-tick simulation cadence,
  16.14 movement vectors, clip radius and vertical clearances.
- Sector triggers 1/2 and the original vertical door tags 6/7/8, including
  neighboring-sector target heights, 6-unit animation steps and reversal.
- Wall/sprite switch tag behavior, one-shot switch pairs, AL-to-Evil-AL action,
  and water-fountain interaction/healing cadence.
- Pickup identities and health/ammunition/flight-time quantities, respawn
  durations, and status-12 permanent pickup behavior.
- HUD/inventory values and optional voxel asset attachment conventions.
- Sound event names, pitch and volume values for pickups, doors and switches, and the layout of the `WAVES.KWV` sample bank (version, count, 32-byte entry headers, concatenated unsigned 8-bit samples at 11025 Hz), as read from `game.c` and `kdmeng.c` in Ken Silverman's source. The loader and playback code are new; no original source or sound data is included, and the bank is read from the user's own `stuff.dat`.

New C++ implementation details include the `BuildGame` module class, the
player controller, the interaction system, pickup lifecycle management,
resource ownership and the host-facing module entry point. These are not
claimed to be migrated source functions or a complete recreation of the
original game's 6,000+ lines.

Not yet ported: weapon selection/firing and projectiles, enemy AI/status-list
behaviors, damage/death/respawn flow, all remaining sector and wall tags
(including swing/revolve/subway/warp systems), audio/music, save/load/replay,
multiplayer game rules, full command/OSD support, original HUD effects, and
`.def` definition-file processing. Runtime services may exist independently;
this KenBuild module does not yet implement those game-specific systems.
