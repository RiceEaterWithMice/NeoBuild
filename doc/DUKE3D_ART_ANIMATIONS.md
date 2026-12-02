# Duke3D ART animation notes

Last updated: 2026-12-01

## Why tile 4895 is intentionally empty

The original Duke3D storm icon is ART tile **4894**, used in the weather-channel
room in `E4L1.MAP` ("It's Impossible"). Its animation alternates between tile
4894 and nonexistent tile **4895**, making the icon blink continuously.

This is documented by the Duke3D InfoSuite's special-texture reference:
https://infosuite.duke4.net/index.php?page=references_special_textures

The Build ART metadata stores the animation frame count in bits 0–5, animation
type in bits 6–7, and animation speed in bits 24–27. Animation types include
oscillating, forward and backward. Format reference:
https://moddingwiki.shikadi.net/wiki/ART_Format_(Build)

## NeoBuild validation policy

The Duke3D module is strict about missing assets, but this pair is not an
installation error:

- ART tile 4894 may animate to empty/nonexistent tile 4895.
- The exception applies only to the exact source/frame pair 4894 -> 4895.
- If tile 4894 points at any other missing frame, startup fails.
- If any other tile points at tile 4895 or another missing frame, startup fails.
- Missing map textures, menu/HUD graphics, sound files, MIDI files, table/palette
  files and other ART animation frames remain fatal.

This is deliberately an exception for a documented original-game behavior,
not a general relaxation of strict content validation.

## Runtime behavior

`BuildArtManager::GetAnimatedTile` resolves an animation to its tile number
without replacing an empty target with the base tile. The renderer already
checks the resolved tile's dimensions and pixel data before binding it. An
empty animation frame is therefore skipped, allowing tile 4894 to blink.

The unit test verifies that a resolved missing frame keeps its frame index.
The Duke3D module smoke test builds a synthetic ART archive containing an
animated tile 4894 and a zero-dimension tile 4895, then loads the real module.
That test guards against reintroducing the startup false positive.

## If another missing-frame error appears

Do not add a broad "ignore missing animation frames" option. Check the specific
tile's `picanm` metadata and the original game's ART/map behavior first. Only
documented intentional empty frames should be allowlisted; other missing frames
must continue to fail with the tile IDs in the diagnostic.
