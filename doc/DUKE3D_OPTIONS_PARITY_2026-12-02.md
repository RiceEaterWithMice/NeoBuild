# Duke3D Options parity implementation — 2026-12-02

## Source behavior

The v1.5 Atomic source archive is the behavior reference. MENUES.C's Options
screen has ten rows: Detail, Shadows, Screen Tilting, Screen Size, Brightness,
Mouse Sensitivity, Mouse Aiming Flip, Sounds, Parental Lock and Record. Its
Sounds submenu has seven rows: Sound, Music, Sound Volume, Music Volume,
Duke Talk, Ambience and Flip Stereo. The original `bar()` widget uses ART
tiles 2489 and 2490 and Left/Right controls.

## Implemented controls

- Detail: toggles high/low texture filtering in the OpenGL tile binder.
- Shadows: enables per-sprite floor shadows in the world renderer.
- Screen Tilting: Off / On / Full; camera roll eases while strafing.
- Screen Size: adjusts a centered gameplay viewport while leaving the UI at
  full window size.
- Brightness: maps the original 0–63 slider to the palette's 0–15 level.
- Mouse Sensitivity: uses the original slider range and four-step UI changes.
- Mouse Aiming Flip: toggles vertical mouse-look inversion.
- Sounds: enables/disables effects and controls master effect volume.
- Music: pauses/resumes MIDI playback and controls its independent volume.
- Duke Talk: filters USER.CON sounds flagged as voice and disables skill
  voice cues when off.
- Ambience: controls range-loop, random-sector and scripted ambience emitters.
- Flip Stereo: forwards to BuildAudio's reverse-stereo setting.
- Parental Lock: filters numbered USER.CON sounds flagged for lockout.
- Record: arms the next level from the title menu or starts/stops in-game
  recording using the module's native .D3D input-event replay format.

All persistent values are serialized in DUKE3D.CFG; recording state is
transient. The old three-field configuration remains supported, with defaults
for newly introduced settings.

## Remaining source-level differences

Parental Lock currently toggles the USER.CON lockout filter but does not
recreate the original password-entry/unlock screen. The Record row writes the
module's .D3D format and cannot produce original Duke3D .DMO files. The
renderer controls are functional approximations: detail changes texture
filtering, shadows draw floor projections, screen size scales the viewport,
and screen tilt applies camera roll. They are not pixel-exact ports of the
original Build renderer.

## Regression coverage and verification

Gameplay tests cover parsing and round-tripping all persistent audio/video
settings, invalid-value boundaries, navigation of all ten Options rows, five
Left/Right sliders, the seven-row Sounds submenu, Parental Lock and Record.
No local compile/run was performed in this session, and CI was not awaited.
