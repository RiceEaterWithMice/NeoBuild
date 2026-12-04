# Build performance improvements — 2026-12-03

## Goal

Reduce clean and repeated C++ build time across the supported Windows, Linux,
macOS and BSD targets without removing any game modules, editor targets or
tests from the CI matrix.

## Baseline evidence

The following GitHub Actions runs were inspected on the pre-change main
revision `49536ef8c505`:

| Workflow/job | Elapsed time |
| --- | ---: |
| Linux matrix workflow | about 3m 7s |
| Windows matrix workflow | about 4m |
| macOS matrix workflow | about 3m 10s |
| FreeBSD amd64 job | 2m 35s |
| FreeBSD ARM64 job | 30m 56s |
| NetBSD ARM64 job | 23m 17s |
| OpenBSD ARM64 job | 34m 54s |

The FreeBSD ARM64 log is particularly useful: its Ninja build has about 112
steps, and the build does not enter CTest until after the lengthy compile/link
phase. CTest itself took about seven seconds. The ARM64 VM compilation, not
the test suite, is the dominant cost. OpenBSD and NetBSD ARM64 show the same
general emulation/VM penalty. Native FreeBSD amd64 is comparatively fast.

## Changes

### Share Duke3D gameplay object files

Previously, the same 17 Duke3D gameplay implementation files were compiled
once for `Duke3DGame` and again for `duke3d_gameplay_tests`. The new internal
`Duke3DGameplay` static library owns those sources. The game shared library
and the unified `neobuild_tests` executable both link that library, so one
build compiles each gameplay source only once. Position-independent code is enabled because
the static objects are also linked into the shared game module.

This keeps test coverage and production implementation identical. It does
not disable gameplay tests or change which sources those tests exercise.

### One C++ test executable, separate CTest cases

The engine, audio, editor, platform, KenBuild gameplay and Duke3D gameplay and
module-smoke test sources are compiled into one `neobuild_tests` executable.
CTest still launches each named suite as a separate process, so tests retain
their isolation, filtering and useful failure names. The optional shareware
integration case is registered only when the reference GRP is present. The
KenBuild host smoke test and Duke3D content-check help test continue to invoke
the real production executables they cover.

This removes the separate in-house test executables without hiding which
subsystem failed. Game-specific test suites are included only when their
corresponding game module is enabled in CMake.

### Precompiled headers

`BUILD_ENGINE_USE_PCH` defaults to ON. CMake PCH is enabled for the large
`BuildEngineRuntime` and `Duke3DGameplay` targets. The two PCH headers contain
commonly repeated standard-library and project interface headers.

Disable PCH for a compiler/platform diagnosis with:

```sh
cmake -S src -B build-no-pch -DBUILD_ENGINE_USE_PCH=OFF
```

PCH is opt-out rather than required, so platforms with compiler-specific PCH
problems retain a straightforward non-PCH build path.

### Compiler cache

The Linux, macOS and FreeBSD CI jobs use ccache, with separate cache paths for
each operating system, architecture and build configuration. Cache keys are
revision-specific with restore prefixes, so later commits can reuse unchanged
translation-unit outputs. FreeBSD ccache storage is kept in the shared
workspace so the host Actions cache can restore and save it around the BSD VM
action.

The cache environment is job-scoped so configure and compile steps use the same
cache directory. When PCH and ccache are both enabled, the CMake helper applies
the compiler-specific PCH options required by ccache (Clang disables embedded
PCH timestamps; GCC enables PCH preprocessing), and CI sets the documented
`pch_defines,time_macros` sloppiness settings. The PCH headers use include
guards for ccache compatibility.

This is most useful for successive commits/PR updates; the first cache fill is
necessarily a cold compile. A cache hit should not be treated as a substitute
for compiling a new or changed source file.

### Avoid duplicate feature-branch CI matrices

The four build workflows previously ran on every branch push and on
pull-request events. Updating a branch with an open PR therefore launched
both a push matrix and a pull-request matrix for the same commit. The push
trigger is now limited to `main`; feature branches continue to be validated
by their pull-request workflow. Manual dispatch remains available.

This reduces duplicate CI work and queue contention. It does not make an
individual compiler invocation faster.

## Deliberately not enabled

CMake unity builds were not enabled globally. Merging many unrelated source
files into one translation unit can introduce static/internal symbol name
collisions, macro leakage and new include-order dependencies. This project
has many platform and game-module combinations; those regressions would be
costly. The shared gameplay target and PCH are lower-risk first steps.

The build parallelism remains at the current per-runner values. Increasing
the job count on emulated BSD ARM64 VMs can increase memory pressure and
context switching; benchmark the new PCH build before changing those values.

## Validation results — 2026-12-03

The complete Linux, Windows, macOS and BSD matrices passed on PR #28 head
`aa340e33f64350afbd7a60798640d46b874567dd`.

All seven Linux configurations passed, all eight Windows configurations
passed, both macOS architectures passed, and all four BSD jobs passed. Each
BSD job ran all 15 CTest tests successfully.

### BSD compilation interval

The following measures the elapsed time between Ninja's first compilation
step and its final link step in the baseline and optimized logs. It excludes
VM boot, package installation, CMake configuration and CTest, making it more
useful for comparing compiler work than the overall workflow duration.

| Target | Baseline compile/link | PCH/shared-target compile/link | Improvement | Ninja steps |
| --- | ---: | ---: | ---: | ---: |
| FreeBSD ARM64 | 26m 52s | 17m 23s | 35% | 112 -> 98 |
| NetBSD ARM64 | 19m 42s | 9m 54s | 50% | 112 -> 98 |
| OpenBSD ARM64 | 27m 11s | 16m 12s | 40% | 111 -> 97 |

These are wall-clock intervals around parallel Ninja work, not summed CPU
time. They are CI observations rather than controlled microbenchmarks, but
they compare the same workflow targets and build settings before and after
the change.

Whole-job timings are noisier because BSD VM provisioning and package
installation vary. In particular, adding ccache to FreeBSD's VM dependency
set increases package setup work on the cold run. The first FreeBSD amd64 job
therefore took longer overall even though its actual CMake build fell from
112 to 98 steps and its logged compilation/link phase improved.

### Other platform measurements

On the same Linux x64 runners/configurations, the observed job time changed
from 93s to 58s for Debug and from 128s to 94s for Release. The Release Ninja
graph changed from 126 to 112 steps. These are first-run observations, so
ccache was cold; ccache reported 91/91 compilation calls cacheable and saved
the cache for subsequent revisions.

The Windows x86/x64/ARM32/ARM64 Debug/Release matrix and both macOS
architectures also passed with PCH enabled.

### Cache follow-up

The first ccache run is a cold fill (all misses). Its cache is saved using
per-platform/architecture/configuration keys with restore prefixes. A later
commit should be measured separately to confirm warm-cache hits; the first
run does not demonstrate the full incremental-cache benefit.

The BSD ARM64 compile-time goal is substantially improved, but the full
workflow still includes VM boot and package setup. The CI times shown by
GitHub Actions should not be presented as pure compiler times.
