# Duke3D player physics work log

Last updated: 2026-12-03 UTC

## Purpose and current scope

This document records the staged player-physics parity work. It is written so
another agent can continue from the current source state without repeating the
source review.

The user requested that Duke3D parity work start with player physics and be
split into small, reviewable parts. This is an explicit execution-order change
from the older roadmap, which listed the early shareware DMO decoder first.

**Current increment: Part 1B — vertical movement, jump and landing.** Part 1A (horizontal momentum) was squash-merged by PR #32 into `main` at
`f05dc8c4bf551a803957eafb6e0564782c5cdf03` after all Linux, Windows, BSD and
macOS checks passed on exact head `d31207e74345f74bdd1d2d11ed0f988f8ccdf205`.
Part 1B adds the source-based normal jump/fall loop on the same 30 Hz simulation
clock; it does not claim that the full player physics system is complete.

## Behavioral reference

The reference reviewed for this increment is the public Duke3D v1.5 Atomic
Edition source release, pinned at
`commercial-game-sources/duke_nukem_3d` commit
`e75bb067c0d3eba8f716b7781a5c5b6ec93cc2d4`. Relevant source areas are
`source/PLAYER.C`, `source/DUKE3D.H`, `source/GLOBAL.C` and
`testdata/USER.CON`. The repository also records that
`screenshots/dukenukem3d-master.zip` matches the key v1.5 source files.
This is a behavioral reference only: do not copy original source, CON scripts
or assets into NeoBuild. The source consultation means this project is not
clean-room development; preserve the licensing note in the parity audit.

The following behavior was verified from the v1.5 reference:

- Player movement updates use `TICSPERFRAME`, which is four ticks of a
  120 Hz engine clock. The player simulation therefore advances at 30 Hz.
- Normal keyboard movement input is 40 units and running input is 80.
  Forward/back and sideways values are clamped independently to -90..90.
  The original does not normalize diagonal keyboard movement.
- Input is transformed through the 2048-unit player-angle circle, then added
  to persistent world-space horizontal momentum.
- Momentum is integrated into position after friction. Releasing the keys
  does not stop the player immediately.
- The Atomic `USER.CON` sets `RUNNINGSPEED` to 53200. Friction is applied
  as a 16.16 fixed-point value. Grounded crouching subtracts `0x2000`;
  underwater movement subtracts `0x1400`. The reference stops very small
  horizontal momentum when both components fall below 2048.
- Active steroids double horizontal movement thrust while the jetpack is off.

The base friction value is a game configuration value. The current increment
uses the verified Atomic v1.5 value of 53200; it must become edition/config
driven when the original CON runtime is implemented. The old global default
of `0xcc00` is not a substitute for parsing the active edition's CON data.

## Part 1A implementation

Branch: `parity/duke3d-player-physics-01-horizontal-momentum`

The current implementation changes `Duke3DPlayerController.cpp` and its
header, plus `Duke3DTraversalSystem.cpp`:

- Stores horizontal X/Y momentum as integer fixed-point velocity instead of
  deriving a fresh displacement from each frame's key state.
- Advances horizontal movement through a 30 Hz accumulator, independent of
  render frame rate.
- Uses independent forward and strafe input components; diagonal movement is
  not normalized.
- Applies the 40/80 walking/running input values and the source's 90-unit
  per-axis input limit. The Run key and always-run setting combine with OR
  semantics, matching the reference.
- Applies 16.16 friction, the grounded-crouch and underwater friction changes,
  and the steroid thrust multiplier.
- Recognizes native sector lotag 2 as underwater without requiring a custom
  `DUKE3D.TRAVERSAL` rule.
- Continues moving after the input is released and lets friction reduce the
  stored momentum.
- Retains the configured traversal horizontal scale for explicit
  NeoBuild-specific traversal rules.
- Uses the engine `ClipMove` service with the source's 164-unit radius and
  `4 << 8` ceiling clearance. Normal and underwater movement use
  `20 << 8` floor clearance; native shallow-water lotag 1 uses `4 << 8`.
  The source also uses that shorter clearance on sprite bridges, which are not
  yet recognized here. The shallow-water proximity check is also simplified
  to the sector tag.
- Applies the final push-out with the source's 128-unit radius, `4 << 8`
  ceiling clearance and `20 << 8` floor clearance.
- The engine collision implementation is still a floating-point approximation,
  not a bit-exact port of original Build `clipmove`/`pushmove`.

The input rotation currently rounds sine/cosine values for the 2048-angle
circle. The original uses its integer sine table. Exact table parity remains
a follow-up rather than being claimed here. The native shallow-water floor
clearance currently uses lotag 1 without the original near-surface test, and
sprite bridges are not detected yet.

## Tests added

`src/Games/Duke3D/Tests/Duke3DGameplayTests.cpp` extends
`TestPlayerMovement` to cover:

- forward acceleration at the 30 Hz simulation rate;
- independent diagonal input without speed normalization;
- grounded crouch and underwater friction modifiers;
- native lotag 2 underwater detection, lotag 1 shallow-water distinction and
  Run/always-run input semantics;
- momentum continuing after key release and decaying under friction;
- focus loss clearing held keys without erasing physical momentum;
- running applying twice the normal input thrust;
- equivalent horizontal movement at 30 Hz and 60 Hz render updates;
- damage-feedback and DMO action-mask checks. The jump check was expanded in
  Part 1B into multi-tic vertical-trajectory and landing tests.

The CMake target is `duke3d_gameplay_tests`, registered with CTest as
`duke3d_gameplay_tests`.

**Validation status:** the initial full-matrix run at the earlier PR head
`38658c120513233f165f80f792fe0208871dda61` built successfully, but the
gameplay tests failed on multiple targets in an older settings-controls test.
That test teleported the player (which correctly resets the 30 Hz accumulator)
and then advanced only one 60 Hz frame, so no horizontal movement tic elapsed.
The test was corrected to advance a full 1/30-second interval.

The correction is in source commit
`2148f13e7ab1120f855d1075249ab240869e7a56`. The subsequent source commits
`829279c326ca5dd166f64848353810f98fcc3268` and
`f472e686848b2905fa052b46abb35167db1618b5` corrected shallow-water and
push-out clearances and added the native lotag 1 distinction test. The final
Part 1A PR head `d31207e74345f74bdd1d2d11ed0f988f8ccdf205` then passed all 21
Linux, Windows, macOS and BSD checks and was squash-merged as
`f05dc8c4bf551a803957eafb6e0564782c5cdf03`. A green unit test still does not
prove parity against the original executable.

## Known gaps deliberately left for later parts

1. **Part 1C — collision and geometry:** wall sliding, step-up/step-down,
   slopes, sector transitions, moving sectors, elevators and sprite bridges.
2. **Part 1D — special traversal:** underwater vertical movement, water entry
   and exit, ladders, jetpack and crouch/standing transitions.
3. **Part 1E — player reactions:** knockback, fall damage/quick-kill thresholds,
   hard-landing feedback, transporter holds, damage movement locks, death and
   respawn transitions.
5. **Input/demo integration:** `ApplyDmoInput` still follows its prior direct
   displacement path and has not been converted to this momentum model.
   Original DMO recording/playback input semantics must be handled in a
   separate bounded change.
6. **Edition configuration:** friction and other physics constants must come
   from the edition-matched CON/runtime data rather than remaining Atomic
   v1.5 constants.
7. **Exact Build collision:** current engine collision is not bit-exact with
   original Build fixed-point `clipmove`/`pushmove`; geometry parity needs
   its own work. Sprite-bridge recognition and the original shallow-water
   near-surface test are still missing.
8. **Other movement modifiers:** the original applies additional friction
   while shrunk and has a grounded knee-weapon special case in its crouch
   friction branch. These remain for a later player-effects/weapon slice.

Do not fill these gaps with arbitrary tuning values or fake behavior. Record
the reference, implement one behavior, and add a regression test for each
part.

## Handoff for the next agent

Start by checking the live PR heads and CI. Part 1B is implemented on
`parity/duke3d-player-physics-02-vertical-movement`, now based directly on
`main` after Part 1A merged. Inspect its PR #33 exact-head workflow results. The next
physics increment after Part 1B is validated should be Part 1C
(collision/geometry). Update this work log,
`doc/DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md`,
`doc/PROGRESS.md`, `doc/INDEX.md` and `src/Games/Duke3D/PORT_STATUS.md`
after each significant change.

## Part 1A validation correction — 2026-12-03

The first run after the collision-parameter review failed the new native
lotag-1 test on all completed Linux and Windows targets. The fixture had left
a custom `water 1 ...` rule loaded, so it was asking the custom rule to behave
like the native tag resolver. The test now shuts down the custom rule table
before checking built-in lotag 1 and lotag 2 behavior.

Correction commit: `d31207e74345f74bdd1d2d11ed0f988f8ccdf205`.
On that exact Part 1A head, Linux, Windows, BSD and macOS workflow families
all passed, including macOS ARM64 after its explicit rerun. All 21 check runs
reported success. PR #32 was marked ready and squash-merged into `main` as
`f05dc8c4bf551a803957eafb6e0564782c5cdf03`.

## Part 1B — vertical movement, jump and landing

Branch: `parity/duke3d-player-physics-02-vertical-movement`, based on `main`
after Part 1A merge commit `f05dc8c4bf551a803957eafb6e0564782c5cdf03`.
PR: [#33](https://github.com/RiceEaterWithMice/NeoBuild/pull/33).

The normal ground/air path now runs inside the same fixed 30 Hz movement loop
as Part 1A. It replaces the previous frame-rate-scaled gravity/jump impulse
with the Atomic v1.5 `PLAYER.C` tic-based model:

- Normal gravity adds 80 BUILD Z units per player tic and caps downward
  velocity at 6144.
- The original floor-following correction and its 768-unit velocity damping
  are applied while grounded.
- Jumping uses the original jump counter, 180-unit counter steps, sine-table
  acceleration, and the 1280 counter limit. Releasing the jump key does not
  cancel a jump already in progress.
- Jumping is rejected when the available floor-to-ceiling distance is not
  greater than `56 << 8`.
- The ceiling stop uses `4 << 8` clearance, resets the jump counter and
  applies the original 128-unit downward separation. Hitting the ceiling while
  moving upward clears horizontal momentum.
- Native shallow-water lotag 1 uses the 34-unit floor offset and water-surface
  easing from the original branch. Its late-jump transition uses the
  source's `-512` vertical velocity.
- A normal-sector landing from vertical speed greater than `6144 >> 1` creates
the original `poszv >> 10` hard-landing movement lock. Shallow-water and
underwater sectors skip this reaction, as in `PLAYER.C`. The lock prevents
horizontal movement while it counts down.

The engine's generated sine table still uses rounded floating-point sine
values, not the original byte-for-byte integer table. The current player
camera/eye-height coordinate contract is also not yet validated against a
matched original executable capture, and the original near-surface shallow
water check remains part of Part 1C/1D work. Ladder, jetpack and underwater
vertical motion still use the previous traversal branches; they are deliberately
left for Part 1D. `ApplyDmoInput` still applies its own per-demo-step movement
bridge rather than feeding vertical controls through the live 30 Hz input
accumulator.

The gameplay tests now cover a multi-tic jump arc after a tap, return to the
floor, minimum jump clearance, 30/60 FPS vertical consistency, a long normal-
sector fall that enters the hard-landing state and blocks horizontal input,
and a shallow-water fall that correctly skips the hard-landing reaction. No local build or CTest run was available in
this session. GitHub CI for Part 1B must be checked on its exact PR head before
calling it validated. Fall damage, falling-counter damage thresholds, death
and associated audio/visual responses remain outside this increment.

The final hard-landing movement-lock regression is in
`59f73609f142b6add3706f8e504d1b7c1e9015df`.
The clean-base branch reconstruction uses code commit
`ac707fd99b8c5a119fafcba273a0bdcd209da86a` and documentation commit
`f4dd9a5f023cb720b3bc32e1885c6308921450d0`. CI is running on the rebased PR head.
### Part 1B CI correction — jump input leaked between frame-rate samples

The first exact-head CI run failed the 30/60 FPS vertical comparison on Linux
ARM64. The controller simulation was not the source of the mismatch: the test
left Space held after the 30 Hz sample, teleported the player, and advanced one
setup tic before taking the 60 Hz sample. Because teleport does not clear
physical input state, that setup tic started a jump early. The test now sends
Space KeyUp before teleporting and settling the 60 Hz sample. The simulation
code was not changed. A source review also caught that `PLAYER.C` suppresses
hard-landing reactions in shallow-water sectors; the normal-sector hard-
landing condition now excludes lotag 1 and has a dedicated regression test. The failing runs were on the previous head
`79a8524f4c3af83436fddc73207a5487a034a228`; the updated test is commit
`5c98ced138a7d1ea25a8261dd1efb206d28ef0a7`. The shallow-water hard-landing
fix and test are commits `830823ca94a79518c303db41c542cb0d57806454` and
`b07327f32f3c55b0d9089d3de4b34173f09fad31`. Recheck the current exact-head
matrix.
