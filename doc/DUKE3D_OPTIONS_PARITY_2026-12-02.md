# Duke3D Options parity — 2026-12-03

## Original layout

The Atomic v1.5 source archive is the behavior reference. MENUES.C's Options
screen has ten rows: Detail, Shadows, Screen Tilting, Screen Size, Brightness,
Mouse Sensitivity, Mouse Aiming Flip, Sounds, Parental Lock and Record. Its
Sounds submenu has seven rows: Sound, Music, Sound Volume, Music Volume,
Duke Talk, Ambience and Flip Stereo. The original `bar()` widget uses ART
tiles 2489 and 2490 and Left/Right controls.

## Implemented controls

- Detail switches texture filtering in the tile binder.
- Shadows enables the module's floor-projected sprite-shadow path.
- Screen Tilting selects Off / On / Full; the current roll behavior remains an approximation.
- Screen Size adjusts a centered gameplay viewport while leaving the menu/UI full-window.
- Brightness maps the 0–63 setting to the active palette brightness.
- Mouse Sensitivity uses the original slider range and four-step UI changes.
- Mouse Aiming Flip toggles vertical mouse-look inversion.
- Sound enables/disables effects and controls master effect volume.
- Music pauses/resumes MIDI playback and controls its independent volume.
- Duke Talk filters USER.CON sounds flagged as voice.
- Ambience controls range-loop, random-sector and scripted ambience emitters.
- Flip Stereo forwards to the engine's reverse-stereo setting.

Persistent settings are stored in `DUKE3D.CFG`. The older three-field
configuration remains supported, with defaults for newly introduced values.

## Parental Lock

The Adult Mode page implements the original Enter Password flow:
- Password entry accepts 1–19 printable, non-space ASCII characters (excluding `#`), displays masked characters, supports backspace and Escape cancellation.
- First-time entry stores a password while leaving the current lock state unchanged.
- A wrong password does not unlock or replace the existing password.
- The correct password unlocks Adult Mode and restores saved wall texture IDs.
- After unlocking, Enter Password can replace the password; re-locking requires the new password.
- Password and lock state round-trip through `DUKE3D.CFG`.

The password transitions are centralized in `Duke3DSettings::SubmitParentalPassword`
and covered by tests for empty/invalid input, first-time setup, wrong/correct
passwords, re-locking, password change and persisted state. Wall filtering is
in `Duke3DParentalLockSystem`; tests cover all three original picture tiles,
idempotent filtering, unlock restoration and map reset. Content censorship is
still partial: this filters the three known interactive wall-picture tiles and
USER.CON sound definitions carrying the legacy lockout flag, not every adult
graphic, animation or scripted effect.

## Record and native demo format

The Record row arms recording for the next level or starts/stops an active
recording. It writes native single-player Duke3D `.DMO` files through the
engine-owned `BuildDemoSystem` service. The old NeoBuild-only `.D3D` event
replay format, class, commands, tests and build entries have been removed.
`.DMO` is the only demo format.

Console commands are `duke_dmo_record <name>`,
`duke_dmo_play <name>` and `duke_dmo_stop`. The service supports v27
shareware and v116 registered/Atomic single-player headers, 12-byte input
records, original 2,520-record batch boundaries and LZW block handling.
Playback feeds the 26 Hz control stream into NeoBuild's current gameplay
simulation; deterministic original-Build simulation and multiplayer DMO are
not implemented. See `DUKE3D_DEMO_PARITY_2026-12-02.md` for format details
and external-fixture limitations.

## Remaining renderer differences and verification

Detail, floor shadows, viewport/status-bar composition and camera roll are
functional approximations, not pixel-identical ports of the original Build
renderer. There are no matched captures from the original executable at the
same map, camera, palette and resolution.

The gameplay test suite covers persistent settings, validation boundaries,
all ten Options rows, Left/Right sliders, the seven-row Sounds submenu,
password state transitions, wall restoration and the Record menu action.
These tests are committed but must be run by CI on the exact current PR head;
no local build/test result is claimed for this follow-up.
