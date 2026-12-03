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
and the gameplay test executable both link that library, so one build compiles
each gameplay source only once. Position-independent code is enabled because
the static objects are also linked into the shared game module.

This keeps test coverage and production implementation identical. It does
not disable gameplay tests or change which sources those tests exercise.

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

## Validation status

The changes have been committed to the
`perf/compilation-times` branch. The new PCH, shared-object graph and cache
configuration still require a fresh complete Linux, Windows, macOS and BSD
matrix on the exact PR head.

No post-change speedup is claimed yet. Compare the new FreeBSD ARM64 elapsed
time and Ninja compile/link timestamps with the baseline above. Also check the
first build (cold cache) separately from a later commit (warm cache), because
those measure different optimizations.
