# AGENTS.md

Starting point for agents working in this repository. Read this first, then
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Detailed references:
[PROJECT_SCOPE.md](PROJECT_SCOPE.md), [docs/DATA_MODEL.md](docs/DATA_MODEL.md),
[docs/UI_DECOUPLING_ANALYSIS.md](docs/UI_DECOUPLING_ANALYSIS.md),
[docs/DATA_SOURCE_COUPLING_ANALYSIS.md](docs/DATA_SOURCE_COUPLING_ANALYSIS.md),
[docs/APPLICATION_STATE.md](docs/APPLICATION_STATE.md),
[docs/TESTING.md](docs/TESTING.md),
[docs/UI_GUIDELINES.md](docs/UI_GUIDELINES.md) and
[customized/index.md](customized/index.md) (all intentional divergences from upstream).

## Repository at a glance

- Product: **ToDoList**, a Windows desktop task manager written in C++/MFC (Unicode).
- Repo layout: `Core/` (native app, libraries, tools) and `Plugins/` (managed/native
  extensions, separate solution).
- Main solution: `Core/ToDoList_Core.sln`.
- **Start project:** `Core/ToDoList/ToDoList.vcxproj` → `ToDoList.exe`.
- Most implementation code is in `Core/ToDoList/*.cpp` but is compiled into the static
  library `Core/ToDoListLib`; the exe project compiles only `StdAfx.cpp` and
  `ToDoList.cpp` and links the library.
- Platforms: `Win32` only. Configurations: `Unicode Debug`, `Unicode Release`.
  Project toolset: `v143` (VS2022), despite legacy `ToolsVersion="14.0"`.
- Source size: ~133k lines in `Core/ToDoList` (167 `.cpp`, 175 `.h`).

## Scope discipline

Follow the user's analysis focus. Default scope for core work:

**Analyze:** `Core/ToDoList`, `Core/ToDoListLib`, `Core/Interfaces`, `Core/Shared`,
`Core/3rdParty`, `Core/3rdParty/Detours`.

**Include only when required:** `Core/TDLTest`, `Core/TDLUpdate`, and optional runtime
DLL projects (`EncryptDecrypt`, `TransText`, `MySpellCheck`, `RTFContentCtrl`,
`FtpStorage`, import/export DLLs, UI-extension DLLs).

**Ignore unless explicitly asked:** `Core/TDLUninstall`, `Core/TDLTransEdit`, and the
entire `Plugins/` tree. Do not read or modify third-party sources to answer a core
question; use the interfaces and Core call sites instead.

## Build and test

No lint or typecheck target exists. Build is the compile check; tests are the behaviour
check.

```bat
:: from repo root
BuildDebug.bat          :: full verification: core + TDLTest + Plugins Debug
BuildFast.bat           :: fast core-only Debug compile check (~3 s after one-file edit)
BuildFast.bat test      :: fast core + TDLTest build (does not run the tests)
BuildRelease.bat
```

Use `BuildFast.bat` for the edit/compile loop (see
[customized/general/GEN-018-fast-incremental-core-build.md](customized/general/GEN-018-fast-incremental-core-build.md)).
It builds only `Core\ToDoList\ToDoList.vcxproj` (and its references) with the pre/post-build
events skipped, so it does not copy outputs to `Plugins\debug`, build plugins or refresh
`version.h`. Run `BuildDebug.bat` before finishing work that affects plugins or packaging.
`ToDoListLib` uses a precompiled header (`StdAfxLib.cpp` creates it); every `Core\ToDoList`
`.cpp` must include `stdafx.h` as its first token or be marked `PrecompiledHeader=NotUsing`
in `Core\ToDoListLib\ToDoListLib.vcxproj`.

```powershell
# single solution build (preferred on a modern machine)
# Use the host-matched MSBuild.exe and PreferredToolArchitecture (see "Windows tooling")
& $msbuild Core\ToDoList_Core.sln /t:Build /p:Configuration="Unicode Debug" /p:Platform=Win32 /m /p:PreferredToolArchitecture=$toolArch
```

```bat
:: unit tests
Core\TDLTest\Unicode_Debug\TDLTest.exe
```

```bat
:: UI performance/artefact harness (interactive desktop; takes over the mouse)
:: runs only CUIPerfTest; see customized/performance/PERF-003-ui-perf-harness.md
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui -uiscroll   :: ListScrollSync only
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui -uiscroll -notches 2 -delay 0 -record :: fast PERF-001 check
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui -uisplitter :: SplitterDrag only
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui -uihold     :: leave app open for manual testing
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui -uiscroll -uihold -record :: manual + JPEG frames
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui -uifix      :: fixtures only, no GUI
Core\TDLTest\Unicode_Debug\TDLTest.exe -ui -nodrag     :: locate windows, no input
```

Before any `-ui` command that moves the mouse, run the alert as its own foreground
command and wait for the full countdown to finish. Do not background it, run it in
parallel with other work, or start `-ui` in the same tool call:

```powershell
pwsh -File .\tools\ui-test-alert.ps1 -Seconds 5
```

The script loops the standard alarm WAV for the whole countdown, falling back to
`System.Media.SystemSounds` and `[console]::Beep` if playback fails; no external
audio CLI is needed. The alert is mandatory: if it fails, you cannot confirm the
sound/foreground, or the user has not acknowledged that the machine is free, do not
start a mouse-moving `-ui` test — ask the user first. Do not emit test beeps or
other sounds outside this alert.

Code coverage (builds `TDLTest`, runs it under the x86 OpenCppCoverage fork, renders
`coverage-report\`); see [docs/TESTING.md](docs/TESTING.md) §4.1 for flags and limits:

```powershell
pwsh -File .\Coverage.ps1
```

Notes:

- `BuildDebug.bat` builds Core, then runs `TDLTest`, then builds `Plugins/ToDoList_Plugins.sln`.
- The root batch scripts call `FindTools.bat`, which locates MSBuild, 7-Zip, rcedit and
  ProjectZip from the environment, `PATH` or standard install locations, and selects the
  architecture-matched MSBuild and `PreferredToolArchitecture` for Win32 targets. See
  [docs/BUILDING.md](docs/BUILDING.md); do not hard-code machine-specific tool paths.
- Outputs: `Core/<Project>/Unicode_Debug|Unicode_Release`; `ToDoList.exe` is also copied
  to `Plugins/debug|release`.
- Runtime plugins are loaded from the **executable directory only**. Copying a DLL
  elsewhere will not make it load.
- Incremental MSBuild does not reliably notice changes to files referenced from
  `ToDoList.rc`, especially bitmaps. After editing `ToDoList.rc`, `resource.h`, or a
  referenced bitmap such as `Core/ToDoList/res/app_toolbar_std.bmp`, delete the
  generated `Core/ToDoList/Unicode_Debug/ToDoList.res` (or force a resource rebuild)
  before building. A stale `.res` can leave the old resource embedded and cause
  toolbar/menu assertions or missing icons even though compilation succeeds. See
  [docs/UI_GUIDELINES.md](docs/UI_GUIDELINES.md) for toolbar image-strip and UI
  implementation details.
- The `-ui` harness is opt-in, needs a foreground interactive desktop, and is the
  acceptance check for splitter/scroll rendering changes. Normal `TDLTest` runs skip
  it. Debug `TDLTest` logs assertions to `%TEMP%\TDLTest_asserts.log` instead of
  showing a dialog; set `TDL_ASSERT_LOG=0` to restore the dialog.

## Debug assertions

Debug builds record every CRT/MFC assertion and suppress the assertion dialog so a
repeated assertion cannot block the application. The default log path is
`%TEMP%\ToDoList_asserts.log`; override it with the environment variable:

```bat
set TDL_ASSERT_LOG=D:\temp\ToDoList_asserts.log
Core\ToDoList\Unicode_Debug\ToDoList.exe
```

- Logging is always on in Debug builds. The log includes a timestamp, process id, the
  assertion message and a stack trace resolved with `dbghelp`/PDB when available.
- Always check `%TEMP%\ToDoList_asserts.log` around Debug app runs: note its size/time
  before launching and confirm it did not grow afterward. Assertions are suppressed
  and do not stop the app, so a successful build or a usable UI does not mean the run
  was clean. Missing toolbar icons or odd layouts are often the visible symptom of
  assertions in `MenuIconMgr.cpp`/`TDLToolbar.cpp`.
- Assertion dialogs are suppressed by default. The first assertion adds a red
  `Asserts (N)` menu immediately to the left of the `Debug` menu. Its submenu lists the
  distinct assertion sources with counts, most frequent first, for example
  `ToDoCtrlDataUtils.cpp(261) [20x]`. Selecting an entry opens the assertion log.
- `TDL_ASSERT_LOG=1` or a path is still accepted; it only selects the log file.
- `TDL_ASSERT_LOG=0` restores stock behaviour: dialog only, no log and no Asserts menu.
- Release builds ignore the variable and have no Asserts menu.
- `Customized` note: [UI-022](customized/ui/UI-022-assert-menu.md).

## Windows tooling

The shell tool runs **PowerShell 7 (`pwsh`)** on Windows, not a POSIX shell.

- Most Unix text tools are provided as binaries on the PATH
- Some names exist only as PowerShell aliases (`ls`, `cat`, `rm`), so prefer real cmdlets and `rg` (bundled ripgrep):
  `Select-String`, `Get-Content`, `Get-ChildItem`, `Measure-Object`, or the dedicated Read/Grep/Glob tools.
- Additionally those tools are available: `git`, `jq`, `yq`, `fd, ``fzf`, `bat`
- `msbuild` and `cl` are **not on `PATH`**. Do not hard-code a Visual Studio install
  path; discover MSBuild with `vswhere.exe` and select the binary that matches the host
  architecture (`PROCESSOR_ARCHITECTURE` / `PROCESSOR_ARCHITEW6432`):
  - **x64 host:** `MSBuild\Current\Bin\amd64\MSBuild.exe` and
    `/p:PreferredToolArchitecture=x64`
  - **ARM64 host:** `MSBuild\Current\Bin\arm64\MSBuild.exe` and
    `/p:PreferredToolArchitecture=arm64`
  - **x86 host** (or fallback when no native-host MSBuild is installed):
    `MSBuild\Current\Bin\MSBuild.exe` with no `PreferredToolArchitecture` override.
  Never use the x86 root `Bin\MSBuild.exe` on x64/ARM64 when a native `amd64`/`arm64`
  copy exists, and do not pass `x64` on ARM64: the x86 MSBuild rejects `arm64` and keeps
  the build on emulated tools. The root batch scripts already do this through
  `FindTools.bat`; when invoking MSBuild directly, match both the MSBuild binary and the
  `PreferredToolArchitecture` value. See [docs/BUILDING.md](docs/BUILDING.md) and
  [customized/general/GEN-017-native-architecture-build-tools.md](customized/general/GEN-017-native-architecture-build-tools.md).

  ```powershell
  $hostArch = if ("$env:PROCESSOR_ARCHITECTURE $env:PROCESSOR_ARCHITEW6432" -match 'ARM64') { 'arm64' }
              elseif ("$env:PROCESSOR_ARCHITECTURE $env:PROCESSOR_ARCHITEW6432" -match 'AMD64') { 'amd64' } else { '' }
  $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
  $find = if ($hostArch) { "MSBuild\**\Bin\$hostArch\MSBuild.exe" } else { 'MSBuild\**\Bin\MSBuild.exe' }
  $msbuild = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find $find 2>$null | Select-Object -First 1
  $toolArch = if ($hostArch -eq 'amd64') { 'x64' } elseif ($hostArch -eq 'arm64') { 'arm64' } else { $null }
  ```
- For `cl`, run a `.bat` that calls the appropriate `VC\Auxiliary\Build\vcvars*.bat` for
  the host/target first (for example `vcvars64.bat` on x64 or `vcvarsarm64.bat` on
  ARM64); quoting the vcvars path inline from PowerShell usually fails.
- Quote Windows paths containing spaces with `& "..."`. `cmd /c` is available when a
  batch file is genuinely required.
- Use the background-process tool for long-running servers/watchers rather than shell
  backgrounding operators.

### Do not use POSIX text-tool idioms in pwsh

The shell is PowerShell, but many agents paste POSIX pipelines. These fail on this
machine and waste a turn. Preferred forms:

- **Never pipe a native command into `head`, `tail`, `more` or `less`.** PowerShell
  closes the pipe when the pager exits, so `git`/`rg` abort with
  `Die Pipe wird gerade geschlossen`. Limit at the source instead:
  - `git log --oneline -20` (or `-n 20`), not `git log --oneline | head -20`
  - `rg -m 30 <pattern> <path>`, not `rg ... | head -30`
  - Or use the dedicated Read/Grep/Glob tools, which take an explicit `limit`.
  - If a real POSIX pipeline is unavoidable, wrap the whole thing:
    `cmd /c "git log --oneline | head -20"`.
- **Windows does not expand `*.cpp` globs for native commands.** `rg pattern A/*.cpp`
  fails with `os error 123` (`...Syntax für den Dateinamen...`). Pass a directory and
  filter with `-g`, or list globs via `-g`:
  - `rg -n "pattern" Core/ToDoList Core/Shared -g "*.cpp" -g "*.h"`
  - `rg -n "pattern" Core/ToDoList` (directory recursion is implicit)
  - Or use the Grep tool with its `include` parameter.
- **Prefer the dedicated tools over shell text commands.** Use Read (with
  `offset`/`limit`) instead of `sed -n`, Grep instead of `rg` in a shell pipe, Glob
  instead of `fd`/`Get-ChildItem`. Each avoids quoting, piping and glob pitfalls.
- **Do not chain independent commands with `;`.** Run them as separate parallel tool
  calls in one message. If they must be sequential, use `&&`. `;` runs even after a
  failure and obscures which command broke.
- **Quote argument values that contain `;`.** PowerShell also treats `;` as a statement
  terminator inside an unquoted token, so an MSBuild switch like
  `/clp:ErrorsOnly;Summary` splits into `/clp:ErrorsOnly` plus a `Summary` command and
  fails with `Der Begriff „Summary“ wird nicht als Name ...`. Quote the whole argument:
  `'/clp:ErrorsOnly;Summary'`, or escape the semicolon as `/clp:ErrorsOnly`;`Summary`.
- `Select-Object -First N` can also break a native pipe; prefer the commands' own
  `-n`/`-m` limits shown above.

## Running processes on this machine

- The user normally keeps an **older ToDoList 6.8.10** instance running for notes and
  comparisons. It allows multiple instances and is unrelated to this repository.
- **Never terminate a ToDoList process you did not start.** Do not use
  `Get-Process ToDoList | Stop-Process` or kill by image name; that would close the
  user's notes instance.
- When launching the app for testing, keep the returned process `Id` and stop only that
  process. If a build fails because `ToDoList.exe` is locked, only the instance this
  agent launched may be stopped.
- Launch test runs against a copy of the tasklist in a temp folder, not the sample or the
  user's live files.
- `-i <ini>` is only honoured if the INI file already exists; otherwise the app silently
  falls back to the default INI (`Core/ToDoList/Unicode_Debug/ToDoList.ini` for Debug).
  Create or copy a valid INI file before using `-i`, and avoid testing against the default
  INI unless you intend to update its `FileStates`/MRU entries.
- To reproduce startup-only behaviour, launch the debug exe with **no arguments** so it
  uses the saved debug INI and its `LastActiveFile`; a bug present at startup may not
  reproduce after opening an explicit tasklist and switching modes at runtime.
- Close test instances you launched before rebuilding (a running exe blocks the link).
  Before stopping any process, verify the PID from `Start-Process`, the executable path,
  and the window title/tasklist; never stop the user's older ToDoList instance at
  `G:\OneDrive\TDL\Better TDL\ToDoList.exe`.

## Code conventions

- `.editorconfig`: **tabs**, tab width 4, trim trailing whitespace. Match surrounding
  style; do not reformat untouched code.
- MFC idioms: `CString`, `COleDateTime`, `CArray`/`CMap`, message maps, `CRuntimeDlg`,
  `CEn*` wrappers from `Core/Shared`.
- Hungarian-ish naming is pervasive: `m_` members, `C` classes, `dw`/`n`/`s`/`b`/`a`
  prefixes. Preserve it.
- Do **not** add comments unless they explain non-obvious logic; the codebase is largely
  comment-light.
- Prefer extending existing helper classes (`CToDoCtrlData`, `ToDoCtrlDataUtils`, shared
  controls) over adding parallel implementations.
- Keep the fixed enum order of `TDC_ATTRIBUTE` / `TDC_COLUMN` stable; append, do not
  reorder.

## Orientation map (where to look)

| Question | Read |
|---|---|
| App startup, command line, single-instance | `Core/ToDoList/ToDoList.h/.cpp` |
| Frame, menus, toolbars, status bar, tasklist tabs, commands | `Core/ToDoList/ToDoListWnd.h/.cpp` |
| Which tasklists are open / active tab | `Core/ToDoList/ToDoCtrlMgr.h/.cpp` |
| Tasklist surface, layout, data ownership | `Core/ToDoList/ToDoCtrl.h/.cpp` |
| Tree/list view tabs, extensions | `Core/ToDoList/TabbedToDoCtrl.h/.cpp` |
| Filter state and presentation rebuild | `Core/ToDoList/FilteredToDoCtrl.h/.cpp` |
| Shared task-view rendering/selection | `Core/ToDoList/TDLTaskCtrlBase.h/.cpp` |
| Tree view / flat list view | `TDLTaskTreeCtrl.*`, `TDLTaskListCtrl.*` |
| Task fields and hierarchy | `Core/ToDoList/ToDoitem.h/.cpp` |
| In-memory DB, edits, undo entry points | `Core/ToDoList/ToDoCtrlData.h/.cpp` |
| Formatting/calculation/matching/sorting | `Core/ToDoList/ToDoCtrlDataUtils.h/.cpp` |
| `.tdl` XML read/write | `Core/ToDoList/TaskFile.h/.cpp` |
| Attribute/column enums | `Core/Interfaces/IEnums.h`, `Core/ToDoList/TDCEnum.h` |
| XML vocabulary | `Core/Interfaces/TasklistSchemaDef.h` |
| Notifications | `Core/ToDoList/TDCMsg.h` |
| Plugin contracts | `Core/Interfaces/ITaskList.h`, `IUIExtension.h`, `IImportExport.h`, `ITaskListStorage.h`, `IContentControl.h`, `IPreferences.h`, `ITransText.h`, `IEncryption.h` |
| Preferences/localisation/theming | `Core/Interfaces/Preferences.*`, `Core/Shared/Localizer.*`, `Core/Interfaces/UITHEME.h`, `UIThemeFile.*` |
| Toolbar/control pitfalls, icon strips, pointer-free UI checks | [docs/UI_GUIDELINES.md](docs/UI_GUIDELINES.md) |

## Core invariants (high-risk if violated)

1. Each tasklist has exactly one `CToDoCtrlData`. Views render it; they never own tasks.
2. Task identity is the `DWORD` task ID, not a tree/list handle.
3. `TODOITEM` (payload map) and `TODOSTRUCTURE` (hierarchy) must stay consistent on
   add/delete/move/undo.
4. Route edits through `CToDoCtrlData` + undo (`CUndoAction`) so modified flags,
   notifications and redo stay correct.
5. Filters rebuild presentations; they must not mutate the data model.
6. Plugin DLLs are discovered in the exe directory; keep built-in formats/content working
   with no plugins.
7. File-format changes require coordinated updates in `TaskFile`, `TasklistSchemaDef`,
   `ToDoCtrlDataUtils` (export/import) and the custom-attribute code, plus a format
   version bump.

## Working safely

- Read the surrounding class before editing; files are large and heavily cross-referenced.
- Avoid “drive-by” reformatting, renames, or comment additions in giant files
  (`ToDoListWnd.cpp`, `ToDoCtrl.cpp`, `ToDoCtrlDataUtils.cpp`).
- Do not change `.vcxproj`/`.sln` project membership for analysis tasks.
- Do not touch `Plugins/` or third-party sources for core analysis.
- Do not edit generated resource IDs by hand unless the task is explicitly about
  resources.
- After code changes, build the affected configuration and run `TDLTest` when practical.
- Never commit unless the user explicitly asks.

## Customization workflow

This repository is a customized fork. Before changing upstream behaviour:

1. Add or update an entry under `customized/` (index plus a category document) with the goal,
   the upstream starting point, files, risks and tests. Pick one category by the primary
   user-visible effect and use its prefix, folder and next free number (see
   [customized/index.md](customized/index.md)):
   - `GEN` → `customized/general/` — cross-cutting/non-visual behaviour, configuration, branding, tooling.
   - `PERF` → `customized/performance/` — startup, open/activation cost, rendering and responsiveness.
   - `TED` → `customized/text-editor/` — comments editor and text-control behaviour.
   - `UI` → `customized/ui/` — windows, menus, toolbars, views, navigation and dialogs.
   Name the file `<PREFIX>-nnn-<keywords>.md`, e.g.
   `customized/performance/PERF-006-tasklist-open-activation-cost.md`; numbers are
   per category and never reused.
2. Prefer an isolated adapter/new class over editing giant upstream files; keep changes
   easy to re-apply after upstream merges.
3. Mark the status (`Proposed`, `In progress`, `Done`, `Deferred`) and update it when the
   change is implemented or revised.
4. Default to preserving upstream behaviour unless the user explicitly asks to change it.

## Analysis output expectations

When asked to analyze or document, prefer producing/updating the root docs and
`docs/`:

- `docs/ARCHITECTURE.md` — system structure, flows, invariants.
- `docs/DATA_MODEL.md` — task/attribute/persistence details.
- `docs/UI_DECOUPLING_ANALYSIS.md` — business-logic ↔ MFC view coupling and UI-replacement feasibility.
- `docs/DATA_SOURCE_COUPLING_ANALYSIS.md` — task-view ↔ data-model coupling, virtual/in-memory documents and alternative data sources.
- `docs/APPLICATION_STATE.md` — INI/registry preferences, session and per-tasklist state, and persist timing.
- `docs/TESTING.md` — test inventory, unit/integration/e2e classification, run limits and coverage feasibility.
- `PROJECT_SCOPE.md` — included/excluded projects and dependencies.
- `customized/index.md` + `customized/<category>/<PREFIX>-nnn-*.md` — all customized behaviour and its rationale.
- `AGENTS.md` — this file.

Include concrete `path:line` references for key claims. Keep raw file dumps out of
documentation; summarize with evidence.

