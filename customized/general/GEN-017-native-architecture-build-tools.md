# GEN-017 — Native-architecture MSBuild and compiler host selection

**Status:** In progress (implemented; host/tool selection verified on ARM64; full plugin build pending)

## Goal

Make the root build scripts use the fastest available host tools on 32-bit x86, x64 and
ARM64 Windows. On ARM64 the x86 MSBuild and x86 MSVC/SDK binaries ran under emulation, and
on x64 the Win32 target could stay on 32-bit host tools with the v143 toolset. The build
outputs stay Win32/x86; only the host process architecture changes.

## Upstream starting point

`FindTools.bat` resolved MSBuild with
`vswhere -find MSBuild\**\Bin\MSBuild.exe`, which returns the x86 root
`MSBuild\Current\Bin\MSBuild.exe` on every machine. Because the MSBuild process was x86,
`Microsoft.Cpp.ToolsetLocation.props` selected `PreferredToolArchitecture=x86`, so plugin
C++/CLI compiles and links used `MSVC\<version>\bin\HostX86\x86\cl.exe` (x86, emulated on
ARM64) even though the installed toolsets include `HostArm64\x86` and `HostX64\x86`.

## Changes

- `FindTools.bat` detects the host architecture from `PROCESSOR_ARCHITECTURE` and
  `PROCESSOR_ARCHITEW6432` (handling x86/x64 processes on ARM64 and x86 on x64).
- `FindVSWhereMSBuild` and `FindCommonMSBuild` search the matching MSBuild subfolder first:
  `arm64` on ARM64 (then `amd64`, then the x86 root), `amd64` on x64 (then the x86 root),
  and the x86 root on 32-bit Windows.
- `FindTools.bat` exports `MSBUILD_ARCH_ARGS` as `/p:PreferredToolArchitecture=arm64` on
  ARM64 and `/p:PreferredToolArchitecture=x64` on x64 (empty on x86). The build and clean
  scripts append it to every MSBuild call so Win32 targets also use the 64-bit/ARM64-hosted
  MSVC and Windows SDK tools with VS 2022's v143 toolset. A caller-provided value wins.
- `BuildDebug.bat`, `BuildRelease.bat`, `CleanDebug.bat` and `CleanRelease.bat` print the
  detected host architecture and pass `%MSBUILD_ARCH_ARGS%` to MSBuild.
- `docs/BUILDING.md` documents the architecture selection and the override variables.

## Files

- `FindTools.bat`
- `BuildDebug.bat`, `BuildRelease.bat`, `CleanDebug.bat`, `CleanRelease.bat`
- `docs/BUILDING.md`

## Risks

- A caller-set `MSBUILD` is still respected; if it is an x86 MSBuild on ARM64, the x86
  toolchain remains in use because MSBuild rejects `PreferredToolArchitecture=arm64` in an
  x86 process. Set `MSBUILD` to the arm64/amd64 copy or leave it unset.
- ARM64-hosted x86 cross tools require VS 2022 17.4+ or VS 2026. Older toolsets without
  `HostArm64` fall back to `Native32Bit` (emulated x86) automatically; if a toolset has
  `HostArm64` without the x86 target, MSBuild fails instead of falling back.
- `MSBUILD_ARCH_ARGS` applies to every MSBuild call in the scripts, including `Clean`;
  this is harmless for clean operations.
- Visual Studio IDE builds are unaffected; `devenv.exe` is already ARM64 native in VS 2026.

## Test notes

- Simulated host detection branches in `cmd`: native ARM64, x64, x86, x86-on-x64,
  x64-on-arm64 and x86-on-arm64 resolved the expected MSBuild path and arguments.
- On this ARM64 machine the plugin compile command line now uses
  `MSVC\14.41.34120\bin\HostArm64\x86\CL.exe` and the ARM64 Windows SDK tool directory
  first; the x64 branch resolves `HostX64\x86` and the x64 SDK directory first.
- A `/clr` x86 probe compiled successfully with `HostArm64\x86\cl.exe` from the v143
  toolset (14.41.34120).
- Full `BuildDebug.bat`/`BuildRelease.bat` runs with the new selection are still to be
  done.
