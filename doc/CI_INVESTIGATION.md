# CI investigation and validation handoff

Last updated: 2026-12-01

## Scope and branch

- Repository: https://github.com/RiceEaterWithMice/NeoBuild
- Pull request: [#8 — Make Duke3D required assets fail fast](https://github.com/RiceEaterWithMice/NeoBuild/pull/8)
- Target branch: `main`
- Working branch: `fix/duke3d-runtime-rendering`
- The investigation started from PR head `89545cd764cf32927335a24e0e67860f3a5e943a`.
- PR #8 was marked ready after the required checks passed and was squash-merged into `main` on 2026-12-02.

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

## Validation results

The corrected commit `97ab83746c2847b40e5cae6d904f54579a621b7e` passed the complete Windows pull-request matrix:

| Configuration | Configure | Build | CTest | Result |
| --- | --- | --- | --- | --- |
| Windows x86 Debug | pass | pass | pass | pass |
| Windows x86 Release | pass | pass | pass | pass |
| Windows x64 Debug | pass | pass | pass | pass |
| Windows x64 Release | pass | pass | pass | pass |

The Windows x64 Release source package and artifact upload also succeeded.

- [Passing pull-request workflow run 46779881933](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46779881933)
- [Passing push workflow run 46779874148](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46779874148)
- Both runs used the exact same PR head `97ab83746c2847b40e5cae6d904f54579a621b7e`.
- All four jobs in each run completed successfully. No cancelled or skipped build/test jobs were counted as passes.
- The PR had no outstanding review threads or submitted reviews at merge time.

## Merge result

- PR: [#8 — Make Duke3D required assets fail fast](https://github.com/RiceEaterWithMice/NeoBuild/pull/8)
- State: merged and closed.
- Merge method: squash.
- Merge commit: [`8db7eba3edb878c9ad3116122c00c13c9eca1b0b`](https://github.com/RiceEaterWithMice/NeoBuild/commit/8db7eba3edb878c9ad3116122c00c13c9eca1b0b)
- Merge date: 2026-12-02 (GitHub timestamp 00:36:23 UTC).
- Main branch was verified at the merge commit immediately after merging.

## Merge policy

The user requested that completed pull requests be merged. PR #8 was marked ready only after every required check was green on the latest commit. It was then merged through GitHub's PR merge endpoint with the expected head SHA, allowing repository merge rules to reject the operation if the PR head had moved or merging was blocked.

## Validation limits

The CI suite builds/tests the engine and Duke3D module on Windows x86/x64. It does not prove visual correctness or full original-game compatibility. No new runtime FPS result, original GRP/ART/MIDI compatibility result, or in-game screenshot validation is claimed by this investigation. Those require a real game-data installation and an actual rendered session.


## Duke3D intentional empty animation frame — 2026-12-01

A user report showed startup aborting at `ART tile 4894 animation references missing or invalid frame 4895`, despite the complete original Duke3D assets being installed.

Source verification identified this as an intentional original-game exception:

- Tile 4894 is the storm icon from the weather-channel room in `E4L1.MAP`.
- Original Duke3D ART metadata intentionally makes it alternate with nonexistent tile 4895, causing it to blink.
- Reference: [Duke3D InfoSuite, special textures](https://infosuite.duke4.net/index.php?page=references_special_textures), which explicitly documents tile 4894 and its nonexistent blinking frame 4895.

The fix is narrow:

1. Duke3D startup allows only the exact animation edge 4894 -> 4895 as an intentional empty frame.
2. All other missing, malformed, or out-of-range animation references still fail startup.
3. The generic ART resolver returns the animated tile index even when that frame is empty. The renderer's existing tile lookup rejects absent pixel data, producing the intended blank animation frame rather than freezing on the source tile.
4. `BuildEngineTests` checks missing-frame index resolution.
5. `duke3d_module_smoke` now creates a synthetic ART archive with tile 4894 pointing at an empty tile 4895; successful module initialization verifies the startup exception.

The regression is tracked in [DUKE3D_ART_ANIMATIONS.md](DUKE3D_ART_ANIMATIONS.md).


### Animation test expectation update

The first CI attempt built successfully but caught one assertion that still expected the old fallback behavior (`GetAnimatedTile(4, 1) == 4`). Since empty frames now resolve to their actual frame ID, the test now expects tile 5 at clock frame 1 and clock frame 3, with tile 6 as the populated middle frame at clock frame 2. This keeps the test aligned with the intended blank-frame rendering semantics.


## PR #9 validation and merge — 2026-12-02

The exact current PR head `94491ea9fa9603521efba02a3faf7faa992d1524` passed the complete Windows matrix:

| Configuration | Configure | Build | CTest | Result |
| --- | --- | --- | --- | --- |
| Windows x86 Debug | pass | pass | pass | pass |
| Windows x86 Release | pass | pass | pass | pass |
| Windows x64 Debug | pass | pass | pass | pass |
| Windows x64 Release | pass | pass | pass | pass |

The Windows x64 Release source package and upload also succeeded.

- [Passing PR workflow run 46784177508](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46784177508)
- [Passing push workflow run 46784171648](https://github.com/RiceEaterWithMice/NeoBuild/actions/runs/46784171648)
- Both runs used head `94491ea9fa9603521efba02a3faf7faa992d1524`.
- The first test run caught one stale assertion expecting the ART resolver to freeze on the source tile. The assertion was corrected to expect the empty target frame ID; the full matrix then passed.
- The PR had no submitted reviews or unresolved inline review threads at merge time.

### Merge result

- PR: [#9 — Handle Duke3D's intentional empty ART animation frame](https://github.com/RiceEaterWithMice/NeoBuild/pull/9)
- State: merged and closed.
- Method: squash.
- Merge commit: [`059a6faf43c382e45fe7e7b852f2b508d1449564`](https://github.com/RiceEaterWithMice/NeoBuild/commit/059a6faf43c382e45fe7e7b852f2b508d1449564)
- Merge date: 2026-12-02 at 01:07:18 UTC.
- The `main` branch was verified at the merge commit immediately after merging.

The allowlist remains limited to the single documented ART animation link 4894 -> 4895. Other missing animation frames and all other required Duke3D assets remain fatal.
