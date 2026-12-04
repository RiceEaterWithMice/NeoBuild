# Platform and CPU architecture support

Last updated: 2026-12-02

This document describes the intended platform matrix and exactly what CI compiles and executes. A successful cross-compile is not described as a native runtime test.

## Supported CI targets

| Operating system | CPU target | CI execution | Window / graphics backend |
| --- | --- | --- | --- |
| Windows | x86 | Native build and tests | SDL2 / OpenGL |
| Windows | x86_64 | Native build and tests | SDL2 / OpenGL |
| Windows | ARM32 | Compile-only with the VS 2022 v143 toolset | Headless |
| Windows | ARM64 | Native ARM64 build and tests | Headless |
| Linux | x86 (i686) | Cross-compile and run Debug/Release tests through QEMU user mode | Headless |
| Linux | x86_64 | Native Debug and Release builds and tests | SDL2 / OpenGL |
| Linux | ARM32 (armhf / ARMv7) | Cross-compile and run tests through QEMU user mode | Headless |
| Linux | ARM64 | Native Debug and Release builds and tests | SDL2 / OpenGL |
| macOS | x86_64 (Intel) | Native build and tests | SDL2 / OpenGL |
| macOS | ARM64 (Apple silicon) | Native build and tests | SDL2 / OpenGL |
| FreeBSD | x86_64 | VM build and tests | Headless |
| FreeBSD | ARM64 | QEMU VM build and tests | Headless |
| OpenBSD | ARM64 | QEMU VM build and tests | Headless |
| NetBSD | ARM64 | QEMU VM build and tests | Headless |

ARM32 is not a supported macOS target. macOS CI therefore covers the two 64-bit architectures that Apple provides on its current hosted runners. Windows ARM32 is retained as a compatibility target, but the current workflow compiles it without attempting to execute ARM32 binaries on an x64 runner. Microsoft removed ARM32-targeting support from the VS 2026 toolchain; the Windows ARM32 jobs deliberately use the VS 2022 hosted image and v143 tools.

Linux x86 uses Ubuntu's GNU `i686-linux-gnu` cross compiler and `qemu-i386` user mode. Both Debug and Release configurations execute their CTest binaries under QEMU. The x86 cross build is headless because the hosted x64 runner does not install a complete set of 32-bit SDL2/OpenGL development libraries. Linux ARM32 uses Ubuntu's GNU `arm-linux-gnueabihf` cross compiler and `qemu-arm` user mode. The compiler supplies its own multiarch library search paths; the toolchain must not pass that same directory again as `--sysroot`. This executes the same CTest targets under emulation instead of treating a successful link as a test pass.

The BSD VM jobs validate the POSIX runtime, filesystem, dynamic loader and socket code on those operating systems. They currently run headless: SDL2 and OpenGL are disabled in those jobs so the OS/CPU port is not conflated with graphics-driver availability.

## CMake presets

Run presets from the `src/` directory:

| Preset | Target |
| --- | --- |
| `win86-debug`, `win86-release` | Windows x86 |
| `win64-debug`, `win64-release` | Windows x86_64 |
| `winarm32-debug`, `winarm32-release` | Windows ARM32 (VS 2022 v143) |
| `winarm64-debug`, `winarm64-release` | Windows ARM64 |
| `linux-x86-debug`, `linux-x86-release` | Linux i686 (32-bit x86) cross build and QEMU test |
| `linux-x64-debug`, `linux-x64-release` | Linux x86_64 |
| `linux-arm64-debug`, `linux-arm64-release` | Linux ARM64 |
| `linux-armhf-release` | Linux ARM32 cross build and QEMU test |
| `macos-x64-release` | macOS Intel |
| `macos-arm64-release` | macOS Apple silicon |

The Linux x86 presets use `src/cmake/toolchains/linux-i386.cmake`; install `g++-i686-linux-gnu` and `qemu-user` before configuring them. The Linux ARM32 preset uses `src/cmake/toolchains/linux-armhf.cmake`. Install `g++-arm-linux-gnueabihf` and `qemu-user` before configuring that preset.

## Platform identity API

`BuildPlatform` reports the compile target rather than the build host:

- `GetOperatingSystem()` and `GetOperatingSystemName()` identify Windows, macOS, Linux, FreeBSD, OpenBSD, NetBSD, DragonFly BSD and generic Unix.
- `GetArchitecture()` and `GetArchitectureName()` identify x86, x86_64, ARM32 and ARM64.
- `GetPointerWidth()` reports the target process pointer width.

The `platform` console command prints the detected target when the game is running. The `platform` suite in the shared `neobuild_tests` executable verifies that the detected architecture agrees with the actual pointer width.

## Platform-specific loader paths

ELF builds use `$ORIGIN` for engine and game-module relative library paths. macOS uses `@loader_path`. Windows relies on its normal DLL search/loaded-module behavior and does not use either RPATH token. This keeps the engine runtime discoverable from the host and game-module directories on each loader.

## Important limitations

- CI compilation does not prove that graphics drivers, audio devices, input devices or a desktop session work on every CPU/OS combination.
- Windows ARM32 is build-only in hosted CI; its tests are not run.
- macOS ARM32 is not a target.
- Linux x86 and ARM32 tests are run under QEMU user-mode emulation, not on physical target hardware.
- The BSD ARM64 jobs use virtual machines and test the headless build; no BSD desktop renderer is claimed.
- The bundled Windows SDL2 import libraries are x86/x64 only. ARM Windows presets disable SDL2/OpenGL until an ARM-native SDL2 binary dependency is added or built.
