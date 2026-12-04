# Duke3D player physics work log

Last updated: 2026-12-03 UTC

## Purpose and current scope

This document records the staged player-physics implementation and its
remaining source-parity work. It is written so another agent can continue
without repeating the original source review.

The user requested that Duke3D parity work start with player physics and be
split into small, reviewable parts. All five slices are now merged into
`main`; the old draft/stack instructions below are historical snapshots and
are superseded by the completion summary here.

## Player physics completion — Parts 1A–1E (2026-12-03)

All five staged player-physics increments have been merged into `main`:

| Part | Scope | PR | Merge commit |
|---|---|---:|---|
| 1A | Horizontal momentum, run/walk thrust and friction | [#32](https://github.com/RiceEaterWithMice/NeoBuild/pull/32) | `f05dc8c4bf551a803957eafb6e0564782c5cdf03` |
| 1B | Normal vertical movement, jump, gravity, floor/ceiling contact and landing | [#33](https://github.com/RiceEaterWithMice/NeoBuild/pull/33) | `ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67` |
| 1C | Collision parameters, shallow-water/bridge classification, portals, steps, slopes and wall sliding | [#34](https://github.com/RiceEaterWithMice/NeoBuild/pull/34) | `934bf35ad34c2dcf4fc256a03ec00b74ac992beb` |
| 1D | Native underwater movement, scuba/oxygen/drowning, jetpack startup and crouch displacement | [#37](https://github.com/RiceEaterWithMice/NeoBuild/pull/37) | `7e22b8a65f96caeca9456788f3276e28ac0abf2c` |
| 1E | Fall damage, quick-kill, hostile floor-sprite knockback, dead-player movement lock and respawn cleanup | [#38](https://github.com/RiceEaterWithMice/NeoBuild/pull/38) | `116a28b9b7286b9f39f8eae91bd435da0951da49` |

PRs #34, #37 and #38 merged in the required dependency order. The resulting movement baseline is on `main`, but this is not complete original Duke3D player or Build physics parity.

**Remaining physics gaps:** collision still uses floating-point distance/circle tests and iterative wall sliding rather than bit-exact Build fixed-point `clipmove`/`pushmove`; wall-aligned sprite collision and complete moving-sector/elevator/operator carry are incomplete; fall damage uses a player-local random seed instead of the original shared engine random stream; the toilet-specific `transporter_hold` interaction is not implemented (do not apply it to every teleporter); landing/death audio and palette/animation presentation remain incomplete; and the DMO input bridge still runs on a separate 26 Hz path that has not been reconciled with live 30 Hz simulation. The optional ladder profile is a NeoBuild extension, not confirmed Atomic v1.5 behavior. Eye-height and full movement timing still need matched original-executable captures.

At this documentation update, the integrated Part 1E merge commit has 17 successful checks, 5 still in progress and 3 skipped.

The current save format is NeoBuild version 9 and reads versions 7 and 8. It is not compatible with original Duke3D save files.

**Boundary:** this is a merged implementation baseline, not proof of bit-exact
Build collision, complete original PLAYER.C behavior or full Duke3D parity.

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
- The first horizontal increment used the wrong final push-out parameters.
  Atomic `PLAYER.C` has two distinct call sites: its normal player path uses
  `PushMove` radius 164 with `4 << 8` ceiling and floor clearances; a separate
  early-return special path uses radius 128, `4 << 8` ceiling and `20 << 8`
  floor. Part 1C corrects the normal player's `PushMove` call to the former.
- The engine collision implementation is still a floating-point approximation,
  not a bit-exact port of original Build `clipmove`/`pushmove`.

The input rotation currently rounds sine/cosine values for the 2048-angle
circle. The original uses its integer sine table. Exact table parity remains
a follow-up rather than being claimed here. The original near-surface
shallow-water test and floor-aligned sprite-bridge detection are covered in
Part 1C below.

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

1. **Shared random ordering:** Part 1E uses the Atomic `krand` LCG recurrence,
   but stores a player-local seed because NeoBuild does not yet expose the
   original shared engine random stream. Other game random calls therefore do
   not advance this seed, so fall damage is not bit-identical to Atomic.
2. **Original interaction locks:** the verified `transporter_hold` assignment
   is started by the toilet interaction in `SECTOR.C`. There is no matching
   toilet interaction in the current module. Do not apply this timer to every
   configured sector teleporter. Locks for fist, access, knee and tripbomb
   actions also need their corresponding source-backed actions.
3. **Damage/death presentation:** Part 1E implements the fall-damage amount,
   quick-kill sprite hiding and dead-player input lock. It does not yet play
   the source scream at falling-counter 38, reproduce the complete landing,
   pain and quick-kill audio/palette effects, or reproduce all death animation
   details.
4. **Input/demo integration:** `ApplyDmoInput` still has a separate 26 Hz
   direct-displacement bridge; it has a dead-player guard but is not converted
   to the live 30 Hz momentum/vertical simulation. Original DMO recording and
   playback semantics need their own parity pass.
5. **Edition configuration:** friction and other physics constants must come
   from the edition-matched CON/runtime data rather than remaining Atomic
   v1.5 constants.
6. **Exact Build collision:** current engine collision is not bit-exact with
   original Build fixed-point `clipmove`/`pushmove`; integer arithmetic,
   wall-aligned sprite shapes, and complete moving-sector pusher/carry behavior
   still need their own work. Part 1C recognizes floor-aligned bridges and
   near-surface shallow water but does not make the collision solver identical.
7. **Other movement modifiers:** original shrink friction and grounded
   knee-weapon movement behavior still need to be connected to their actual
   gameplay effects. The custom ladder behavior remains a NeoBuild extension,
   not a source-backed Atomic ladder implementation.

Do not fill these gaps with arbitrary tuning values or fake behavior. Record
the reference, implement one behavior, and add a regression test for each
part.

## Handoff for the next agent

Start by checking the live PR #34, #37 and #38 heads and exact-head
CI. Parts 1A/1B are merged. The stack is Part 1C (#34) → Part 1D (#37) →
Part 1E (#38); do not merge a child first. Part 1D uses save version 8 on its
own branch. Part 1E advances that format to version 9, with backward readers
for versions 7 and 8. No local build or CTest was run for Parts 1D or 1E.
After the parent PRs merge, retarget the children in order and re-run CI on
their resulting heads. Update this work log,
`doc/DUKE3D_PARITY_ROADMAP_AND_AGENT_HANDOFF.md`, `doc/PROGRESS.md`,
`doc/INDEX.md`, the parity audit, project memory, conversation archive and
`src/Games/Duke3D/PORT_STATUS.md` after each significant change.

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
matched original executable capture. Near-surface shallow-water classification
is now implemented in Part 1C; native swimming, scuba, jetpack and crouch behavior are implemented in Part 1D.
The separate 26 Hz `ApplyDmoInput` path still applies its own per-demo-step movement
bridge rather than feeding vertical controls through the live 30 Hz input
accumulator.

The gameplay tests cover a multi-tic jump arc after a tap, return to the floor,
minimum jump clearance, 30/60 FPS vertical consistency, a long normal-sector
fall that enters the hard-landing state and blocks horizontal input, and a
shallow-water fall that correctly skips the hard-landing reaction. Part 1B
passed the full exact-head Windows, Linux, macOS and BSD matrices on
`13348651292f6c3cdf166a5a6e0d5bad4400e231` and was squash-merged by PR #33 as
`ef6c05b66f8b4c09e887c5e0d8f08e4756ac1c67`. No local build or CTest run was
performed. Fall damage, falling-counter damage thresholds, death and associated
audio/visual responses remain outside this increment.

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


## Part 1C — collision and geometry

Branch: `parity/duke3d-player-physics-03-collision-geometry`
PR: [#34](https://github.com/RiceEaterWithMice/NeoBuild/pull/34), merged to
`main`; merge commit `934bf35ad34c2dcf4fc256a03ec00b74ac992beb`. PR head: `e16cc65b3f65811ca78be4d38f565b7a6332b77c`.
The PR-head matrix had 20 successful checks and one OpenBSD ARM64 check still
in progress when merged; see the current combined integration CI note above.

Source review corrected an important collision-parameter distinction in the
normal player path. Atomic v1.5 `PLAYER.C` uses:

- `getzrange` with a 163-unit search distance to determine floor/ceiling hits
  and detect floor sprites. The player controller now passes 163 for both the
  horizontal movement classification and vertical floor query, regardless of
  crouch state.
- `clipmove` radius 164, ceiling clearance `4 << 8`, and floor clearance
  `4 << 8` for effective shallow-water sectors or sprite bridges, otherwise
  `20 << 8`.
- A final `pushmove` radius 164 with both ceiling and floor clearances set to
  `4 << 8` in the normal player path.

The radius-128 / 4-unit ceiling / 20-unit floor `pushmove` previously cited
for the player is in a separate special early-return branch, not the normal
movement path. Part 1C corrects the normal controller call. The source also
treats lotag 1 as shallow water only when the floor hit is a sector and the
player is within `PHEIGHT + (16 << 8)` of the true sloped floor. If the floor
hit is a non-bridge sprite, lotag 1 remains effective; a sprite whose cstat
contains both bits 1 and 32 is a bridge and overrides the water classification.

Implementation updates:

- Adds `IsShallowWaterSurface` using the actual sloped floor height, the
  source near-surface distance and the floor-hit kind. Deep lotag-1 sectors
  do not receive the shallow-water clearance.
- Adds `IsOnSpriteBridge` using `GetZRange`'s sprite floor-hit encoding and
  the original cstat bit test. Bridges use the short floor clearance and
  the normal 40-unit player floor offset, not the shallow-water 34-unit one.
- Corrects the normal player `PushMove` call to radius 164 and 4-unit
  ceiling/floor clearances.
- Updates the generic engine collision service so floor-aligned sprites are
  not treated as circular horizontal walls by `ClipMove` or `PushMove`.
- Limits neighboring-sector floor following to the vertical room the player
  can actually fit through: 20 BUILD units for normal floors and 30 units
  for near-surface shallow water. This prevents a broad `GetZRange` portal
  search from pulling the player up onto a step that `ClipMove` will reject.
- Rechecks the active sector after portal movement. The vertical controller
  re-queries the actual sector floor each tic, so walkable steps, slopes and
  moving floor planes are followed by the grounded player.

Player tic ordering now follows the original: vertical floor/ceiling contact and
landing state are resolved before horizontal thrust and collision. This means
a newly-created hard-landing counter blocks horizontal movement on the same
tic, rather than waiting for the following tic.

Regression coverage added:

- Crossing a connected portal with a walkable floor step (the new sector floor
  is followed on subsequent vertical tics), rejecting an excessive step-up,
  and stepping down onto a lower floor after moving outside the broad neighboring
  sector range query. The step-down room is deliberately longer than that query
  radius so it proves the player is following the destination floor.
- Near-surface lotag-1 passage using the four-unit floor clearance, deep
  lotag-1 behavior using the normal twenty-unit clearance, and rejection of
  neighboring floor following when a step exceeds the available clearance.
- A cstat-33 floor sprite acting as a bridge without becoming a circular
  horizontal obstacle.
- Diagonal wall contact that blocks the inward component but keeps the
  tangent slide.
- Same-tic hard-landing lock: movement input pressed immediately before floor
  contact produces no horizontal displacement on the landing tic.
- Following a sloped floor with a test that verifies the floor height actually
  changes along the traveled path, and following a floor plane moved while the
  player is standing on it.
- Engine-level `ClipMove`/`PushMove` checks for floor-aligned sprites.

These changes do not make the engine collision implementation bit-exact to
original Build. It still uses floating-point wall-distance/circle tests and
an iterative slide solver; wall-aligned sprite collision, original integer
clipmove/pushmove arithmetic and complete moving-sector carry/pusher rules
remain limitations. The floor-motion regression covers plane re-query and
ground following, not every original elevator/sector operator behavior.

No local build or CTest was run while preparing this increment. PR #34 was
subsequently merged into `main` (merge commit `934bf35ad34c2dcf4fc256a03ec00b74ac992beb`). The final Part 1E
integration matrix on `116a28b9b7286b9f39f8eae91bd435da0951da49` is the current cross-platform validation run;
its live status is recorded in the completion summary at the top of this
document. Do not infer a full platform pass from the earlier 20/21 PR-head result.


## Part 1D — water, scuba, jetpack and crouch

Branch: `parity/duke3d-player-physics-04-special-traversal`
Parent: Part 1C PR #34, now merged into `main`.
Source reference: Atomic v1.5 `source/PLAYER.C` at
`commercial-game-sources/duke_nukem_3d@e75bb067c0d3eba8f716b7781a5c5b6ec93cc2d4`.

### Implemented behavior

- Native underwater sectors (lotag 2) use the source's fixed vertical input:
  348 BUILD units per tic, capped at six 256-unit steps in either direction.
  Releasing input approaches zero by 256 units per tic. Native water does not
  apply normal gravity, and the original floor/ceiling limits are retained.
- Underwater movement takes priority over jetpack movement, matching the
  original update order.
- Scuba supply is consumed only while in a native underwater sector. Without
  active scuba, air lasts 15×26 player tics; after that the drowning damage
  accumulator applies one health point every eight tics. Leaving water restores
  the air timer.
- Jetpack startup uses the original 11-tic ramp, adding 128 BUILD units of lift
  per startup tic. Space and crouch/down input apply the original 2048-unit
  vertical changes. The floor and ceiling limits use the source offsets.
- Crouching no longer shrinks the player's collision radius or sprite height.
  It moves the player position down by 11 BUILD units per normal player tic,
  including the airborne path, while the player sprite retains the normal
  38-unit height.
- The unconfigured custom-water traversal profile keeps its prior behavior.
  It is distinct from native lotag-2 Atomic water.
- Ladder movement remains a NeoBuild `DUKE3D.TRAVERSAL` extension. The
  reviewed Atomic v1.5 `PLAYER.C` has no corresponding ladder physics, so
  the extension is not represented as original-game parity.

### State and save compatibility

The Part 1D branch records remaining air tics, partial drowning damage and
the jetpack startup tic in save format version 8. Part 1E adds the fall-damage
random seed and advances the current stacked branch to version 9. Version 9
continues to read version 7 and version 8 files; fields not present in older
files receive their defaults. This is NeoBuild's save format and is not
compatible with the original Duke3D save format.

### Regression coverage

`TestPlayerSpecialTraversalPhysics` covers the 348-unit swim impulses,
256-unit release damping, absence of underwater gravity, oxygen countdown,
drowning cadence, scuba consumption only while submerged, re-entry behavior,
the 11-tic jetpack ramp and controls, water priority over jetpack, and the
crouch displacement with the unchanged player sprite height. The existing
save/load test now verifies that the new traversal state survives save/load.

### Remaining limits and validation

- There is no matched runtime capture against an original Atomic game for the
  underwater, scuba, jetpack or crouch cases yet.
- Scuba amount is represented in seconds in the current player state; it is
  decremented at the player-physics tic rate while submerged.
- The oxygen HUD/audio cues and drowning presentation remain incomplete.
- The demo-input bridge still has its separate 26 Hz step and needs a dedicated
  parity pass; this increment does not claim DMO simulation equivalence.
- Exact Build collision and full moving-sector carry remain Part 1C limits.
- No local build or CTest was run while preparing this change. PR #37 was
  subsequently merged (merge commit `7e22b8a65f96caeca9456788f3276e28ac0abf2c`). Its final updated branch
  head's ten check runs were cancelled during the later stack update, so the
  combined integration matrix on `116a28b9b7286b9f39f8eae91bd435da0951da49` is the current CI evidence.

Part 1E is also complete and merged. The Atomic source's `transporter_hold`
timer is tied to its toilet interaction; there is no equivalent toilet
interaction in the current module, so do not trigger that timer for ordinary
configured teleporters.



## Part 1E — fall reactions, knockback and death movement lock

Branch: `parity/duke3d-player-physics-05-fall-reactions`
PR: [#38](https://github.com/RiceEaterWithMice/NeoBuild/pull/38), merged to `main`; merge commit `${m38}`.
Parent chain at implementation time: Part 1D PR #37 on Part 1C PR #34; both parents are now merged.
Source reference: Atomic v1.5 `source/PLAYER.C` and `source/SECTOR.C` at
`commercial-game-sources/duke_nukem_3d@e75bb067c0d3eba8f716b7781a5c5b6ec93cc2d4`.

### Implemented behavior

- The falling counter increases only when downward velocity is greater than
  2400, and remains capped at 255. Part 1B supplies the original 80-unit
  per-tic gravity and 6144-unit maximum fall speed.
- Landing damage is applied on the predicted contact tic when the falling
  counter is greater than 9. The amount is
  `falling_counter - (TRAND & 3)`, and fall damage bypasses armor.
- A falling counter greater than 62 triggers quick-kill and hides the player
  sprite. The player is placed at the floor limit for the death transition.
- Floor-sprite knockback follows the original conditional path: the Z-range
  floor hit must be a living configured actor, its sprite `xrepeat` must be
  greater than 24, and the player's sprite Z must be within 84 BUILD units of
  the enemy sprite Z. The impulse uses the original 2048-angle sine-table
  direction and the `sintable << 4` magnitude.
- Dead players no longer move through keyboard input, normal fixed tics or the
  DMO input bridge. The player sprite remains hidden after quick-kill until
  respawn.
- Respawn clears the fall counter, hard-landing lock and movement velocities,
  restores health/armor, resets timed traversal state and makes a quick-killed
  player sprite visible again. The game flow still owns life consumption and
  map reload.

### Random-state boundary

The Atomic `krand` recurrence is reproduced as
`seed = seed * 1664525 + 221297`, and the high 16 bits provide the value used
by `TRAND & 3`. NeoBuild currently has no original shared Build engine
`randomseed` service; this work stores a player-local seed in player state.
The random step is therefore deterministic and saveable, but it does not
reproduce the original game's shared call ordering. Do not describe this as
bit-identical fall-damage randomness. A later engine-level shared RNG should
replace the isolated state once its consumers and save semantics are migrated.

### Save compatibility

The current stacked branch uses NeoBuild save format version 9. It appends the
fall-damage seed after the Part 1D traversal fields. The reader accepts
versions 7, 8 and 9. Version 7 has neither Part 1D nor Part 1E fields; version
8 has Part 1D fields but no fall-damage seed. Older fields use their default
values. No original Duke3D save compatibility is claimed.

### Regression coverage

`TestPlayerFallReactions` exercises the ten-tic fall-damage threshold and
damage range, armor bypass, quick-kill above 62, sprite hiding, keyboard and
DMO dead-player movement locks, direct respawn visibility/state restoration,
and the floor-sprite `xrepeat > 24` knockback boundary. The existing
save/load test now verifies that the fall-damage random state survives.

### Deliberately not implemented

- The Atomic `transporter_hold` timer is assigned by the toilet interaction
  path in `SECTOR.C` (29×2 tics); it is not a universal teleporter lock.
  NeoBuild has no matching original toilet interaction yet, so it is not
  attached to ordinary `DUKE3D.TRAVERSAL` portals.
- The original scream at falling-counter 38, hard-landing/quick-kill sound
  effects and complete pain/death palette/animation responses are not present
  in the current sound and presentation integration.
- Source movement locks for fist, access, knee and tripbomb actions need those
  matching game actions before their original lock timing can be implemented.

### Validation

The first Part 1D and Part 1E BSD attempts also exposed a stale ccache PCH: the cache restored a Duke3D PCH built against an older `Duke3DPlayerState.h`. Part 1D now invalidates the FreeBSD ccache namespace and removes `pch_defines` sloppiness in `.github/workflows/ci-bsd.yml`. The Part 1E run that began before the parent workflow update still used the old BSD workflow and failed for the same reason; it does not validate the new cache fix. Part 1E must incorporate the updated Part 1D base and run a fresh exact-head matrix. The Part 1E branch now includes the updated Part 1D workflow commit as a merge parent, and its next CI run must be checked against that merged head.

No local build or CTest was run while preparing Part 1E. PR #38 was merged
after its final branch-head workflow had three successful Linux checks and
sixteen cancelled checks. The combined mainline integration run on merge
commit `116a28b9b7286b9f39f8eae91bd435da0951da49` is therefore the current platform validation target; see
the live status in the summary at the top of this work log. A matched-runtime
capture against original Atomic has not been performed.

