# Duke3D licensing notes

## Original Duke3D source

The Duke3D v1.5 release says its game source is covered by the GNU GPL
version 2 or, at your choice, a later version. Its README also says that the
original game data is still owned by 3D Realms and must not be redistributed
without separate permission.

The menu, status bar, player and tile-name files in that release were used to
check how the original game behaves and which ART tile numbers it uses. The
C++ files in this module were written for BuildGameSDK. This work did not copy
original C source files, CON scripts, maps, ART files, sounds, music or other
game assets into the module.

This is not a formal clean-room record: the person making these changes read
the original source directly. Do not describe this work as clean-room
development. Keep the source reference and this note with the project so a
reviewer can see what was consulted.

### Behavior facts read for single-player spawning and map events

While adding `Duke3DSpawnRules` and `Duke3DMapEventSystem`, the original
`GAME.C` and `ACTORS.C` were read to learn which map sprites are removed in
single player (palette marks, player starts, skill-gated lotags), how ambient
sound markers use sound flags, and how the Episode 1 crashing vehicle behaves
(speed, sink rate, 26 x 8 tick lifetime, explosion interval, screen shake).
Those numbers are game facts taken from that reading. The C++ here was written
fresh against BuildGameSDK. The ambient re-trigger interval is this port's own
choice because it was not carried over.

## Ken Silverman's BUILD code

The Duke3D archive also contains a separate BUILD editor source file named
`SRC/BUILD.C`. Its header points to a separate `BUILDLIC.TXT` for its terms.
The supplied source listing does not show that license file,
so its terms cannot be checked from the material reviewed here.

The Duke3D work in this branch does not copy code from `SRC/BUILD.C`. Do not
copy, adapt or ship that file, or other Ken Silverman files with unclear terms,
until the correct license is found and reviewed. The Duke3D README credits
Ken for allowing some BUILD source to be included in that release; that is not
a blanket license for every BUILD file or for a new commercial use.

## Dual licensing the project

The repository has GPL version 3 text at `.github/LICENSE.md`, but there is
no root `LICENSE` file or simple file-by-file license policy. Confirm which
project files that GPL text is meant to cover before making a release. A file
inside `.github` does not, by itself, make the licensing of every source file
clear.

To offer a commercial license as well as a free license:

1. Make a list of every project file and who owns its copyright.
2. Get a signed agreement from each contributor that gives the project owner
   the rights needed to offer both licenses. A note saying that someone
   contributed code is not the same as permission to relicense it.
3. Keep SDL2, Dear ImGui, OpenAL Soft and other third-party code under their
   own licenses and keep their notices with them.
4. Keep the original Duke3D data separate. The GPL on the game source does not
   give permission to sell or redistribute the original art, maps, music or
   sounds.
5. Find and review the separate BUILD license before using any Ken-authored
   source. Do not guess what its terms say.
6. Publish the exact commercial terms and a clear license notice for each
   part of the product. Have a software lawyer review how the game DLL, engine
   and third-party libraries are distributed together.

A commercial license can only cover code whose rights the seller controls.
Offering a second license does not cancel GPL rights already given to people
who received the code.

## Edition-parity source boundary

The v1.5 source reference identifies itself as Atomic Edition. Its menu code
distinguishes shareware from registered/full editions, so the module now
selects the original Help or How to Order entry from the active game data.
This work continues to use source as a behavior reference, not code to copy
into the DLL. It is not clean-room development.

The original release README states the game source is GPLv2 or later, while
the original game data remains separately copyrighted. A dual-license offer
for NeoBuild can cover only code whose copyright holders have granted the
required rights. It does not change the licence of original third-party code
or provide rights to redistribute proprietary game data. BUILD source in the
archive points to a separate `BUILDLIC.TXT` which must be found and reviewed
before adapting any Ken-authored code.

See [`doc/DUKE3D_PARITY_AUDIT.md`](../../../doc/DUKE3D_PARITY_AUDIT.md)
for the feature-by-feature matrix and remaining work.

This file records the source checks made for this module. It is not a license
grant or legal advice.
