# Porting guide

This template is intended to make the repeatable PS4 build and packaging work easier. The port itself still needs project-specific engineering.

## Before bringing in an upstream project

1. Identify the upstream language, build system and license.
2. Check whether its dependencies support the PS4 x86-64 FreeBSD target used by OpenOrbis.
3. Identify platform-specific code: filesystem paths, sockets, threading, audio, video, input, timers and system calls.
4. Separate portable application code from desktop-only platform backends.
5. Confirm which runtime assets and modules must be shipped in the PKG.

## Choose the right integration approach

- **Small C/C++ project:** copy the required source into `src/` and headers into `include/`.
- **Existing Make/CMake project:** adapt its compiler, target triple, sysroot, include paths and linker flags for OpenOrbis. Avoid invoking the host compiler for PS4 objects.
- **Large upstream project:** keep the upstream source in a clearly named directory and add a dedicated build step that produces PS4-targeted static libraries or objects.
- **SDL2 project:** leave `USE_SDL2=1` and use the SDL2 PS4 port provided by the workflow.
- **Native API project:** set `USE_SDL2=0`, replace the SDL2 example source and link only the PS4 system libraries actually required.

## Dependency checklist

For each dependency, record:
- Upstream URL and exact version or commit.
- License and required notices.
- Whether it builds for the OpenOrbis target.
- Required configure/build flags.
- Headers, libraries and runtime files needed by the final PKG.

Do not link desktop Linux binaries or libraries into a PS4 executable. A successful host build is not evidence of target compatibility.

## Package layout

- Executable: generated as `eboot.bin`.
- Application metadata and icon: `sce_sys/`.
- Additional PS4 modules: `sce_module/`.
- Application runtime data: `assets/`.

Keep runtime paths consistent with the paths your application opens on the console. Test case-sensitive paths and writable locations on the PS4.

## Validation and console testing

The workflow validates the PKG structure and checks for required package entries. It cannot verify runtime behavior. Install and test on the target PS4, record the firmware and environment, and keep a project-specific list of errors, causes, changes and test results.
