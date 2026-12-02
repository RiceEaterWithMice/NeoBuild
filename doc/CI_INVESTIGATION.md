# CI investigation and validation handoff

Last updated: 2026-12-01

## Scope and branch

- Repository: https://github.com/RiceEaterWithMice/NeoBuild
- Pull request: [#8 — Make Duke3D required assets fail fast](https://github.com/RiceEaterWithMice/NeoBuild/pull/8)
- Target branch: `main`
- Working branch: `fix/duke3d-runtime-rendering`
- The investigation started from PR head `89545cd764cf32927335a24e0e67860f3a5e943a`.
- The PR is a draft and has not been merged. Do not merge it while checks are failing, cancelled, or still running.

## Failure evidence

Two workflow runs were inspected for the above head:

- [Run 46772537286](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46772537286)
- [Run 46772544306](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46772544306)

The x86 Debug and x64 Debug configurations both reached the test step after a successful configure and build. Both failed the same assertion in `duke3d_gameplay_tests`:

```
FAILED: idle weapon tile is selected from configuration
```

CTest reported one failed test out of six. This was a real product/test regression, not a compiler or linker failure.

The Release matrix jobs and the other jobs in each run were cancelled after a matrix failure because the workflow had `strategy.fail-fast: true`. A cancelled job is not a pass and must not be counted as a completed validation. The Windows workflow now sets `fail-fast: false` so the remaining x86/x64 Debug/Release jobs can finish and report their own outcomes.

## Root cause

In `src/Games/Duke3D/Gameplay/Duke3DWeaponSystem.cpp`, `Duke3DWeaponSystem::Initialize` declared the standard Duke3D `IdleTiles` and `FireTiles` arrays, then allocated `visuals_` with value-initialized `WeaponVisual` entries. Each `WeaponVisual` defaults all tile IDs to `-1`.

The initializer previously did not:
1. Copy `IdleTiles[index]` and `FireTiles[index]` into each runtime visual.
2. Call `LoadVisualDefinitions()` to apply `DUKE3D.WEAPONS` overrides.

Consequently, the visual-definition test wrote a valid configuration mapping for the pistol (idle tile 50, fire tile 51), selected the pistol, and still received `-1` from `GetHudTile()`. The test was exposing a genuine initialization bug.

## Corrective change

The initializer now follows this order:

1. Allocate one visual entry for every declared weapon.
2. Seed idle/fire ART IDs from the built-in Duke3D mappings.
3. Load and apply optional `DUKE3D.WEAPONS` overrides.
4. Validate the final visual references against the active asset manager when one is supplied.
5. Validate required fire-sound aliases against the game sound bank when one is supplied.

This preserves the intended behavior: the built-in table supplies known base mappings, while the optional configuration can replace individual weapon rows. The asset check is still performed against the final IDs, so a referenced missing/invalid tile causes initialization failure in the real game module.

The gameplay test already selects `Duke3DWeapon::Pistol` before checking the configured pistol idle tile; the fix belongs in the production initializer rather than weakening or bypassing that assertion.

## Required validation after the fix

Do not mark PR #8 ready or merge until the latest head has all of these results:

| Configuration | Required result |
| --- | --- |
| Windows x86 Debug | configure, build, and all CTest tests pass |
| Windows x86 Release | configure, build, and all CTest tests pass |
| Windows x64 Debug | configure, build, and all CTest tests pass |
| Windows x64 Release | configure, build, all CTest tests pass, and source package step succeeds |

Also verify:

- `duke3d_gameplay_tests` passes, including the configured pistol tile assertion.
- `duke3d_module_smoke` passes with its strict synthetic ART, tables, palette, sound, and MIDI fixture.
- `duke3d_content_check` still treats missing required assets as errors by default.
- The latest CI runs refer to the same PR head SHA; older green runs do not validate a newer commit.
- No run is counted as successful when one of its required jobs is cancelled or skipped.
- The PR has no unresolved blocker review comments and is marked ready for review before merge.

## Merge policy for this work

The user has explicitly requested that completed pull requests be merged. For PR #8, merge only after every required check is green on the latest commit and the PR is ready for review. Use the repository's enabled merge method and preserve branch protection; do not bypass failing checks or required approvals. After merging, record the merge commit SHA and final CI run links in this document and `doc/PROGRESS.md`.

## Validation limits

The CI suite builds/tests the engine and Duke3D module on Windows x86/x64. It does not prove visual correctness or full original-game compatibility. No new runtime FPS result, original GRP/ART/MIDI compatibility result, or in-game screenshot validation is claimed by this investigation. Those require a real game-data installation and an actual rendered session.
