# GEN-018 — Fast incremental core build (precompiled headers, core-only script)

**Status:** Done (built Debug and Release; TDLTest passes; timings measured on ARM64)

## Goal

Cut the wait after changing one or two files in `Core/ToDoList`. An incremental build of
the whole solution took about 12 s even for a one-line edit, so every edit-and-compile cycle
was slow for a developer and for an AI agent that wants to verify a change quickly.

## Upstream starting point

- `Core/ToDoListLib/ToDoListLib.vcxproj` compiled the ~175 `Core/ToDoList/*.cpp` files into
  the static library with **no precompiled header**: it set
  `PrecompiledHeaderOutputFile` but never `PrecompiledHeader`, so every translation unit
  parsed `StdAfx.h` (`afxwin.h`/MFC/CRT) from scratch. Only the exe project
  (`StdAfx.cpp` → `ToDoList.pch`) used a PCH.
- Every build went through `Core/ToDoList_Core.sln`, which also builds ~20 plugin projects
  and the .NET Markdown project and runs every project's pre/post-build event. The 27
  post-build events alone sum to ~7 s; `TDLTest.vcxproj`'s Debug post-build event also runs
  the full test suite (~6 s) on every solution build.
- `ToDoList.vcxproj`'s pre-build event spawns `powershell` + `version.ps1` (~0.9 s) on every
  build even when `version.h` is unchanged.

## Changes

- `Core/ToDoListLib/ToDoListLib.vcxproj`: both configurations now use
  `PrecompiledHeader=Use` / `PrecompiledHeaderFile=StdAfx.h`.
- `Core/ToDoList/StdAfxLib.cpp` (new): one-line PCH creator for the library. `StdAfx.cpp`
  cannot be compiled into the library as well as the exe because it also defines the
  `COMPILE_MULTIMON_STUBS` globals, which then collide at link time (LNK2005).
- `TDLDebugFormatGetLastErrorDlg.cpp` is the only library source whose `#include "stdafx.h"`
  is not the first token (it sits inside `#ifdef _DEBUG`), so it is marked
  `PrecompiledHeader=NotUsing`.
- `BuildFast.bat` (new): Debug core-only build for the edit/compile loop.
  - Builds `Core\ToDoList\ToDoList.vcxproj` (with `ToDoListLib` and the other project
    references) only, not the solution, plugins or the .NET project.
  - Passes `/p:SolutionDir=<repo>\Core\` (the library uses `$(SolutionDir)` for its
    output folders) and `PostBuildEventUseInBuild=false` so the plugin/exe copy steps and
    the test run in the post-build events are skipped.
  - Passes `PreBuildEventUseInBuild=false` only when `version.h` already exists; on a fresh
    tree the pre-build event runs once to generate it.
  - Optional `test` argument also builds `Core\TDLTest\TDLTest.vcxproj` with
    `BuildProjectReferences=false` (the references were just built) and post-build events
    disabled.
  - No `PAUSE`; returns MSBuild's exit code so agents can check success.

## Timings (ARM64, 12 cores, Debug)

| Scenario | Before | After |
|---|---|---|
| One lib file touched, whole solution (`BuildDebug` path) | ~12.1 s | ~11.3 s |
| No-op whole solution | ~10.3 s | ~10.6 s |
| One lib file touched, `BuildFast.bat` | — | ~3.2 s |
| One large lib file (`ToDoListWnd.cpp`) touched, `BuildFast.bat` | — | ~3.5 s |
| `BuildFast.bat test` | — | ~5.7 s |
| Full `ToDoListLib` rebuild + link (Debug) | minutes | ~11–12 s |
| Full `ToDoListLib` rebuild + link (Release) | minutes | ~16 s |

The whole-solution build is still dominated by the post-build events (in particular
`TDLTest.vcxproj` running the ~6 s test suite as a Debug post-build event, which
`BuildDebug.bat` then runs a second time). That behaviour is left as upstream has it;
`BuildFast.bat` is the intended inner loop and `BuildDebug.bat` remains the full
verification (plugins + tests).

## Files

- `Core/ToDoListLib/ToDoListLib.vcxproj`
- `Core/ToDoList/StdAfxLib.cpp` (new)
- `BuildFast.bat` (new)
- `AGENTS.md`, `docs/BUILDING.md`, `customized/index.md`

## Risks

- Enabling the PCH changes the library's compiler command line (`/Yu"StdAfx.h"`), so the
  first build after this change recompiles the whole library once. Any new `.cpp` added to
  `Core/ToDoListLib` must include `stdafx.h` as its first token or be marked
  `PrecompiledHeader=NotUsing` (otherwise C1010).
- `BuildFast.bat` does not copy `ToDoList.exe`/`TDLTest.exe` into `Plugins\debug` or
  `Core\ToDoList\Unicode_Debug` and does not build plugins, so it is not a substitute for
  `BuildDebug.bat` before packaging or plugin work. It also does not update `version.h`
  when it already exists (the build number can lag until a full build runs).
- `SolutionDir` is passed with an escaped trailing backslash (`Core\\`) because an unescaped
  trailing `\` before the closing quote swallows the remaining MSBuild arguments.

## Test notes

- `BuildFast.bat` after touching `TDCSort.cpp`, `ToDoListWnd.cpp` and
  `ToDoCtrlDataUtils.cpp`: exit 0, 2.9–3.5 s.
- `BuildFast.bat test`: exit 0, links `TDLTest.exe`.
- `TDLTest.exe`: 310454/310454 tests SUCCEEDED.
- Release `ToDoList.vcxproj` full rebuild with the PCH: exit 0.
- Full solution `Unicode Debug` build after a fast build: exit 0, no unexpected recompiles.
