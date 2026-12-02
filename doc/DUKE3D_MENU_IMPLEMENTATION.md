# Duke3D menu and title intro

The Duke3D menu is rendered by the game module through BuildGameView; it does not use
platform-window APIs or the engine's generic text overlay. Menu text is composed from
the original ART font tiles so that glyph dimensions, spacing and palette behavior
come from the game data.

## Shareware ART tiles

The first shareware GRP's ART archives provide the menu assets:

| Tile | Use | Shareware dimensions |
| ---: | --- | ---: |
| 1141 | BIGHOLE title/menu backdrop | 128 x 128 |
| 2456 | Menu panel (load/save screens) | 320 x 200 |
| 2457 | Menu heading bar | 256 x 19 |
| 2492 | 3D Realms intro card | 320 x 200 |
| 2493 | Beta/title intro card | 320 x 200 |
| 2497 | DUKE NUKEM title lettering | 187 x 41 |
| 2498 | 3D title lettering | 67 x 26 |
| 2499 | Main menu logo | 203 x 32 |
| 2813–2819 | Animated menu cursor frames | ART animation frames |
| 2820 | Large-font cursor | 25 x 21 |
| 2940–2965 | Large A–Z font | 12 x 15 glyphs |
| 2930–2939 | Large 0–9 font | 12 x 15 glyphs |
| 3072+ | Mini-font glyphs | Variable |

The large font also maps punctuation to its dedicated ART tiles (hyphen, period, comma,
exclamation, question mark, semicolon, colon and apostrophe). The mini font follows the
original four-pixel glyph advance, with a five-pixel space.

The Atomic/Plutonium Pak sprites (2502 and 2503) are empty in the supplied shareware
ART set. They are checked at runtime and only drawn when a full-game data set provides
them; no fake replacement art is generated.

## Startup sequence

The shareware title sequence displays the 3D Realms card for seven seconds, fades into
the beta title card, and animates the DUKE NUKEM and 3D lettering into place. The
registered-only logo.anm playback is not part of this shareware sequence and is not
required. The sequence advances from frame delta time and can be skipped with a key or
mouse button; the input used to skip is consumed so it cannot also activate the menu.

The main menu follows the six-entry order in MENUES.C: New Game, Options, Load Game,
Help/How to Order, Credits and Quit. BIGHOLE (tile 1141) is tiled behind the main
menu in every edition. The original in-game menu is drawn over the live game view
with the Duke logo and seven entries; it does not use the MENUSCREEN panel or a
MENUBAR heading plaque. Episode and skill selectors use MENUBAR, while the original
Help and Credits views are full-screen ART pages. MENUSCREEN is used by save/load
screens. The four original How to Order pages are tiles 3270–3273. The optional
Plutonium Pak emblem (tile 2503) uses the original sine-driven shade pulse.

## Edition-specific menu selection

The v1.5 source is an Atomic Edition reference, while the checked-in GRP is
shareware. The original main menu has six entries in either edition; the
fourth entry is Help for registered/Atomic and How to Order for shareware.
Without a custom DUKE3D.EPISODE file, the module builds the episode list from
the stock E1L1, E2L1, E3L1 and E4L1 map files that are actually present.
`DUKE3D.EDITION` selects `auto`, `shareware`, `registered` or `atomic`.
Auto mode checks for `LOGO.ANM` / Episode 4 first, then Episode 2/3, and
otherwise selects shareware. Shareware-only menu tiles are validated only
for the shareware edition.

## Verification

duke3d_gameplay_tests verifies intro timing and skip semantics. The shareware smoke
test checks that the required menu, title-card, cursor and font tiles exist in the
actual DUKE3D.GRP, renders the initial intro frame, advances the intro to completion,
and then starts each shareware map through the real game module.


## Shareware menu parity follow-up

The menu and intro paths are compared against the released Duke3D source files MENUES.C, GAME.C, PREMAP.C, SOUNDS.C and GAMEDEF.C, plus the supplied shareware DEFS.CON / USER.CON. Menu movement uses KICK_HIT, confirmation uses PISTOL_BODYHIT and backing out uses EXITMENUSOUND. The title reveal plays PIPEBOMB_EXPLODE three times, FLY_BY once and NITEVISION_ONOFF when it finishes. These definitions are split between DEFS.CON and USER.CON, so legacy loading checks both files. An explicit DUKE3D.SOUNDS manifest must include the optional menu/intro aliases listed in Data/DUKE3D.SOUNDS.shareware.example.

PREMAP.C reads five alternate palettes from LOOKUP.DAT after the palette lookups: water, slime, title, DREALMS and ending. Logo() switches to alternate palette 3 for DREALMS, alternate palette 2 for BETASCREEN, then restores the gameplay palette. The supplied GRP contains these palettes, GRABBAG.MID, and the relevant menu/intro VOC sounds. It contains no ANM files; the original logo.anm call is inside the VOLUMEALL registered/full-version build only. The shareware intro is the DREALMS / BETASCREEN ART-card sequence and timed logo reveal, not a movie file. The title track is selected from the first MUSIC 0 entry in DEFS.CON, with GRABBAG.MID as the stock shareware fallback. It continues under the main menu and is replaced by the map's episode track when gameplay starts.


## Menu parity implementation follow-up

The menu state machine now uses the original in-game entry order: New Game,
Save Game, Load Game, Options, Help/How to Order, Quit to Title and Quit Game.
Escape returns to gameplay. The game view remains visible behind this menu; the
Duke logo replaces the generic pause plaque/panel. The title screen tiles
BIGHOLE in registered and Atomic data sets as well as shareware.

Registered/Atomic Help is backed by the original TEXTSTORY and F1HELP tiles
(3280 and 2445). Credits cycles through the original ART pages 2504–2506.
The options page uses the original heading-bar placement and a compact menu
layout, but only exposes settings that this module currently implements:
always-run, mouse aiming flip and mouse sensitivity. The sensitivity slider
uses the original SLIDEBAR/SLIDEBAR+1 ART widgets and Left/Right input. The full
original video, sound, parental-lock and recording controls remain outstanding.

Difficulty confirmation now selects the four original Duke speech sounds:
JIBBED_ACTOR6, BONUS_SPEECH1, DUKE_GETWEAPON2 and JIBBED_ACTOR5. Entering the
in-game menu stops active effects, matching the original FX_StopAllSounds
behavior, while music is paused separately.

The original v1.5 source has `which_demo` initialized to zero with an adjacent
comment explaining that playback was disabled after a demo-playback crash.
This branch restores the original BIGHOLE backdrop but does not add native
`.DMO` playback. The module's existing `.D3D` input-event replay format is
not compatible with stock Duke3D demos. Native attract-demo support remains
a separate parity item.


Registered and Atomic startup currently skip the shareware ART intro rather than
playing the wrong sequence. Native `LOGO.ANM` decoding is still missing, so the
registered/Atomic movie is not yet reproduced.

The original slider track and thumb are ART tiles 2489 and 2490. The
sensitivity value is clamped by the module's configuration range and mapped
onto the original 0–63 widget range.
