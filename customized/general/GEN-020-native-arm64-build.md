# GEN-020 — Native ARM64 (Windows on ARM) build

| Field | Value |
|---|---|
| Status | Proposed (feasibility study and implementation plan; no implementation yet) |
| Upstream baseline | ToDoList 9.3.DP7 (`custom` @ `63fc1aacc`) |
| Scope | `Core/` solution: application, static libraries, core extension DLLs, `TDLTest`, Detours and zlib. `Plugins/` and the installer are follow-on work; `TDLUninstall`/`TDLTransEdit` are out of scope. |
| Default | Win32 builds are unchanged. ARM64 configurations are additive; no behaviour change for x86. |
| Related | [GEN-017](GEN-017-native-architecture-build-tools.md), [GEN-018](GEN-018-fast-incremental-core-build.md), [../index.md](../index.md), [../../docs/BUILDING.md](../../docs/BUILDING.md), [../../docs/TESTING.md](../../docs/TESTING.md) |

## Goal

Build and ship a native Windows on ARM (`ARM64`) `ToDoList.exe` instead of running the
x86 build under emulation. [GEN-017](GEN-017-native-architecture-build-tools.md) already
made the *host* tools native on ARM64; this change makes the *target* native as well.

The application stays C++/MFC. There is no UI-framework port, no data-model or file-format
change, and no change to task identity or the core invariants in `AGENTS.md`.

## Short answer

**Yes, it is feasible.** There is no architectural blocker: MFC/ATL, the Windows SDK, the
ARM64 CRT, Detours, zlib and C++/CLI all have ARM64 support on the target toolchain, and
the relevant Windows components are ARM64X on Windows 11 ARM64.

It is not a configuration-only change. The codebase was written for Win32 only and was
never 64-bit clean, so the main effort is a 64-bit (LLP64) correctness pass, plus build
configuration, third-party rebuilds and runtime verification.

| Area | Effort | Risk |
|---|---|---|
| ARM64 project/solution configuration, manifests, build scripts | Low/medium | Low |
| Detours and zlib ARM64 builds, link paths | Low | Low |
| 64-bit pointer/handle correctness fixes | Medium/high, iterative | **High** (unknown truncations, runtime crashes) |
| Detours hooking and legacy browser/MSXML runtime checks | Medium | Medium |
| Plugins, installer and packaging | Follow-on | Medium |

## Current state

- The solution has 28 projects; every project is `Win32` only (for example
  `Core/ToDoList/ToDoList.vcxproj:4-11`, `Core/TDLTest/TDLTest.vcxproj:4-11`,
  `Core/RTFContentCtrl/RTFContentCtrl.vcxproj:4-11`). The solution platform map in
  `Core/ToDoList_Core.sln` has no ARM64 entry.
- [GEN-017](GEN-017-native-architecture-build-tools.md) changed only the *host* selection
  (`FindTools.bat`, `MSBUILD_ARCH_ARGS`). The build scripts still request a Win32 target:
  `BuildFast.bat:27` (`SET PLATFORM=Win32`), `BuildDebug.bat:45` and `BuildRelease.bat:66`
  (`/p:Platform="Win32"`), and the plugin solution is built as `Mixed Platforms`
  (`BuildDebug.bat:129`, `BuildRelease.bat:176`).
- Native dependencies are x86 binaries: `Core/3rdParty/Detours/lib.x86/detours.lib` and
  `Core/3rdParty/Zlib/zlibstat.lib` / `zlibstatD.lib`. Link paths are hard-coded to
  `lib.x86` and the x86 zlib library.
- The application manifest declares `processorArchitecture="X86"`
  (`Core/ToDoList/RES/todolist.exe.manifest:5,15`; embedded via `Core/ToDoList/ToDoList.rc:3975`).
- `Core/3rdParty/XPTabCtrl.cpp:379` unconditionally enables x86 inline assembly
  (`__USE_MASM__`), and `Core/3rdParty/3rdParty.vcxproj:165` compiles that file.
- Numerous 32-bit assumptions remain in the application and shared code (section 3).

## Feasibility checks performed

Checked on the ARM64 development machine on 2027-01-01 (VS 2026 18.13, MSVC 14.52 and
side-by-side 14.33/14.41/14.44, Windows SDK 10.0.26100.0).

| Area | Result | Evidence / notes |
|---|---|---|
| Host tools | Ready | ARM64 MSBuild/cl/SDK tools are installed and selected by GEN-017. The ARM64 SDK/CRT libraries needed by the app exist: `legacy_stdio_definitions.lib`, `odbc32.lib`, `odbccp32.lib`, `dbghelp.lib`, `gdiplus.lib`, `msimg32.lib`. |
| MFC/ATL ARM64 | Works, but component install needed for the active toolset | 14.33 has `afxwin.h` and 36 ARM64 MFC/ATL files (libraries and PDBs); 14.41/14.44 have headers but 0 ARM64 libs; 14.52 has only ATL (`atls.lib`). A minimal MFC app compiled and linked as `AA64` with 14.33. Runtime `C:\Windows\System32\mfc140u.dll` is ARM64X. `v143` currently resolves to 14.41/14.44, so the MFC/ATL ARM64 component for the chosen v143 (or v145) toolset must be installed. |
| Detours | Source builds for ARM64 | `Core/3rdParty/Detours` has ARM64 support (`detours.h` `_ARM64_` branch, `detours.cpp` ARM64 blocks, `disolarm64.cpp`). I compiled `detours.cpp modules.cpp disasm.cpp image.cpp creatwth.cpp strsafe.cpp` with ARM64 `cl` and archived an ARM64 (`AA64`) `detours.lib`. The existing untracked `Core/3rdParty/Detours/lib.ARM64/detours.lib` is actually **x86** (`14C machine (x86)`) and must be rebuilt. `Detours.vcxproj` is an NMake project; `system.mak` selects `X86` when `PROCESSOR_ARCHITEW6432` is set (32-bit host process), so ARM64 builds must force `DETOURS_TARGET_PROCESSOR=ARM64` and use ARM64 tools. |
| zlib | Source builds for ARM64 | The checked-in zlib 1.1.x C sources compile cleanly for ARM64 without `ASMV` (12 core files tested). `GVMAT32.ASM` (x86) and the legacy `crtdll.lib` are not needed for a portable build. The checked-in `zlibstat*.lib` are x86 and must be rebuilt. |
| C++/CLI / .NET | Works | `cl /clr` ARM64 compiled, linked and ran a mixed-mode ARM64 exe against .NET Framework 4.8.1 ARM64 (`C:\Windows\Microsoft.NET\FrameworkArm64\v4.0.30319\clr.dll`; `Framework` is x86 and `Framework64` is x64). `TDLMarkdownBridge` and the C++/CLI plugin bridges are therefore viable; C# AnyCPU plugins can run on the ARM64 .NET Framework. |
| Windows components | Native/ARM64X present | `msxml3.dll`, `ieframe.dll`, `mshtml.dll`, `msftedit.dll` and `hhctrl.ocx` in `System32` are ARM64X; `mfc140u.dll`, `vcruntime140.dll` and `msvcp140.dll` are ARM64X. |
| Entry point | Works | `wWinMainCRTStartup` links on ARM64 (verified with the minimal MFC test). |
| Not yet verified | Pending | Full app/extension link; Detours hooking at runtime (`DarkMode.cpp`, `TreeListSyncer.cpp`); legacy WebBrowser/MSHTML and MSXML3 behaviour; `XPTabCtrl` C fallback correctness. |

## Required changes

### 1. Solution and project configuration

- Add `Unicode Debug|ARM64` and `Unicode Release|ARM64` configurations to the core
  projects (app, `ToDoListLib`, `Shared`, `Interfaces`, `3rdParty`, Detours, extension
  DLLs, `TDLTest`) and an ARM64 solution platform to `Core/ToDoList_Core.sln`.
- Remove or conditionalize x86-only project settings:
  - `TargetMachine>MachineX86` (`Core/ToDoList/ToDoList.vcxproj:108,176`,
    `Core/TDLTest/TDLTest.vcxproj:94,145`, and the other projects);
  - `ImageHasSafeExceptionHandlers` (SAFESEH is x86-only;
    `ToDoList.vcxproj:110,180`);
  - `Midl` `TargetEnvironment>Win32` (`ToDoList.vcxproj:67,134`);
  - `IgnoreSpecificDefaultLibraries>libc` if the linker rejects it.
  - Keep `EntryPointSymbol=wWinMainCRTStartup` (verified on ARM64).
- Give each platform its own output and intermediate directories. Today they are shared
  (`ToDoList.vcxproj:51-56`, `Shared.vcxproj:51-54`, `ToDoListLib.vcxproj:46-51`), which
  would mix x86 and ARM64 objects and binaries. The post-build copies to
  `Plugins\debug`/`Plugins\release` (`ToDoList.vcxproj:118-124,186-194`) must also use an
  ARM64-specific location so an ARM64 build does not overwrite x86 plugins.
- Add a platform argument/option to `BuildFast.bat`, `BuildDebug.bat` and
  `BuildRelease.bat` (and clean scripts) and add an ARM64 platform for the plugin solution
  build (`BuildDebug.bat:129`, `BuildRelease.bat:176`). `FindTools.bat` host selection can
  be reused unchanged.
- Fix the manifests. `Core/ToDoList/RES/todolist.exe.manifest:5,15` (also
  `Core/ToDoList/res/todolist.exe.xp.manifest`, `Core/3rdParty/app.manifest`,
  `Core/ConvertRTFToHTML/res/todolist.exe.manifest`, `Core/TDLUpdate`,
  `Core/TDLUninstall`, `Core/TDLTransEdit`) use `processorArchitecture="X86"`. On ARM64
  this breaks side-by-side activation of the Common Controls v6 dependency; use `*` or an
  architecture-specific value.

### 2. Third-party libraries and build paths

- Rebuild `detours.lib` for ARM64 and make the link path platform-conditional in
  `Core/ToDoList/ToDoList.vcxproj:109,179`, `Core/TDLTest/TDLTest.vcxproj:86,136`,
  `GanttChartExt`, `KanbanBoard`, `WorkloadExt`, `ConvertRTFToHTML` and `TDLUpdate`
  (currently `..\3rdParty\Detours\lib.x86\detours.lib`).
- Rebuild zlib for ARM64 (`zlibstat.lib`/`zlibstatD.lib` or per-platform folders) from the
  checked-in C sources, omitting `ASMV`/`GVMAT32`. Replace the hard-coded pragmas in
  `Core/Shared/Unzipper.cpp:11` and `Core/ConvertRTFToHTML/ConvertRTFToHTMLDlg.cpp:20`,
  and the library items in `Core/3rdParty/3rdParty.vcxproj:240` and
  `Core/RTFContentCtrl/RTFContentCtrl.vcxproj:219-220`.
- Fix `Core/3rdParty/XPTabCtrl.cpp:379`: do not define `__USE_MASM__` for non-x86
  targets (the file already has a C fallback guarded by `#ifndef __USE_MASM__`). MSVC
  ARM64 does not support inline `__asm`; `3rdParty.vcxproj:165` compiles this file, so it
  is a hard compile blocker. Verify the fallback produces the same rotated bitmaps.

### 3. 64-bit (LLP64) correctness

This is the dominant risk. Win32 code implicitly truncates pointers and handles to
`DWORD`/`LONG` in many places; on ARM64 the upper 32 bits are lost and the result is a
crash or silent corruption. Compile with warnings enabled (`C4311`, `C4302`, `C4244`) and
audit for pointer-to-`DWORD` casts, `GWL_WNDPROC`, `EDITSTREAM`, item data and sort
callbacks.

| Area | Locations | Issue / fix |
|---|---|---|
| Window subclassing | `Core/Shared/Subclass.cpp:329,359` | `SetWindowLong(hwnd, GWL_WNDPROC, (DWORD)proc)` truncates the window procedure. Use `SetWindowLongPtr`/`GWLP_WNDPROC`/`LONG_PTR`. Used app-wide, so this is a first-order crash. |
| RTF streams | `Core/Shared/RichEditBaseCtrl.cpp:1398,1414,1433` | `EDITSTREAM.dwCookie` is `DWORD_PTR`, currently assigned `(DWORD)&...`. Cast to `DWORD_PTR`; otherwise comments read/write fails. |
| Tree/list item data | `Core/Shared/TreeListSyncer.cpp:939-948,1067-1073,2164/2170,2280-2288`; `Core/Shared/TreeListSyncer.h:236-256`; `Core/ToDoList/TDLTaskCtrlBase.cpp:333,338`; `Core/ToDoList/TDLTaskTreeCtrl.cpp:345,600,1222,1257,1749`; `Core/Shared/TreeListCtrl.cpp:830,1835,2547`; `Core/Shared/TreeListSelectionHelper.cpp:158` | `CTreeListSyncer` stores item data as `DWORD`, but the task-tree/columns view links the list to the tree by storing an `HTREEITEM` in `lParam` (`TLSL_RIGHTDATA_IS_LEFTITEM`/`TLSL_LEFTDATA_IS_RIGHTITEM`). Widen the syncer APIs and item data to `DWORD_PTR`/`LPARAM` (task IDs remain DWORD values). Breaks task-tree/columns sync and selection on 64-bit. |
| Preferences pages | `Core/ToDoList/PreferencesDlg.cpp:604,639` | Stores `CPreferencesPageBase*` as `(DWORD)` in tree item data; opening Preferences will cast a truncated value back to a pointer. Use `DWORD_PTR`. |
| Task dialogs | `Core/Shared/MessageBox.cpp:36,44-83,336` | Hand-rolled `TASKDIALOGCONFIGEX`/callback uses `LONG` instead of `LONG_PTR` for `lpRefData`/`lpCallbackData`, so `cbSize` and field offsets are wrong on 64-bit. Use the SDK `TASKDIALOGCONFIG`/`PFTASKDIALOGCALLBACK` (Windows Vista+). On failure the current code returns `IDCANCEL`. |
| Combo/dialog helper | `Core/Shared/DialogHelper.h:150-156`; `Core/ToDoList/TDLTimeTrackerDlg.cpp:326,350,394,411,535,575` | `FindItemByDataT` compares `ctrl.GetItemData(nItem) == (DWORD)itemData`, truncating pointers passed through the templated helper. Use `DWORD_PTR` and pass `pTDC` safely. |
| Find results | `Core/ToDoList/TDLFindResultsListCtrl.cpp:461`; `Core/ToDoList/TDLFindResultsListCtrl.h:66` | `SetItemData(nIndex, (DWORD)pRes)` truncates the result pointer (`GetItemData` already returns `DWORD_PTR`). |
| Outlook import | `Core/ToDoList/TDLOutlookImportItemsDlg.cpp:238,273` | Stores `LPDISPATCH` as `(DWORD)` in tree item data. |
| Task icon sort | `Core/ToDoList/TDLTaskIconDlg.cpp:244` | `SortItems(SortFunc, (DWORD)this)` truncates the callback context. |
| Remote file dialog | `Core/Shared/RemoteFileDialog.cpp:492` | `SortItems(SortProc, (DWORD)&m_mapItems)` truncates the callback context. |
| Tree/list sort | `Core/Shared/TreeListSyncer.cpp:3915,3933` | `ListView_SortItems(..., (DWORD)&map)` truncates the callback context; pass `(LPARAM)`. |
| Tab notifications | `Core/Shared/TabCtrlEx.h:61`; `Core/Shared/TabCtrlEx.cpp:494` | `NMTABCTRLEX::dwExtra` is `DWORD` but carries `DRAWITEMSTRUCT*` for `TCN_POSTDRAW` (also used for colours/indices). Widen to `LPARAM`/`DWORD_PTR`. |
| Menu lookup | `Core/Shared/EnMenu.cpp:310` | Casts `HMENU` to `(DWORD)` and compares `(HMENU)dwItem`; use `DWORD_PTR`/`HMENU` to avoid handle sign-extension mismatches. |
| Core extension DLLs | `Core/GanttChartExt/GanttCtrl.cpp:1509,1527`; `Core/WorkloadExt/WorkloadCtrl.cpp:1612,1632`; `Core/KanbanBoard/KanbanCtrl.cpp:2152` | Same pointer-in-`DWORD` sort/header item-data pattern; fix while adding ARM64 configs. |
| Updater | `Core/TDLUpdate/TDLWebUpdater.cpp:361` | `CUnzipper(..., (DWORD)this)` truncates the callback object; use `DWORD_PTR` if `TDLUpdate` is shipped for ARM64. |
| Diagnostics only | `Core/Shared/FileMisc.cpp:2140-2161,2259` | `GetAppModuleHandles` stores `HMODULE` values in a `CDWordArray`, and `LogAppModuleState` prints them with `%08X`. Use `CArray<HMODULE>`/`DWORD_PTR` and `%p`/`%IX`. Not app-critical but should be fixed. |
| Legacy/unused | `Core/3rdParty/RichEditThemed.cpp:86,210-211` (not in a core `.vcxproj`); `Core/3rdParty/SimpleHtml.h:744` (appears unused); `Core/Shared/WebBrowserCtrl` `long` HWND wrapper | Fix if these are ever enabled; test Markdown preview/BrowserDlg on ARM64. |
| Debug output | `Core/ToDoList/TDLTaskTreeCtrl.cpp:889-912` | `(DWORD)hti` in `TRACE` format strings only. |

These fixes also make an x64 build possible; ARM64 is not materially harder than x64
once MFC ARM64 is installed.

### 4. Runtime and deployment considerations

- **Detours hooks**: `Core/Shared/DarkMode.cpp` and `Core/Shared/TreeListSyncer.cpp` hook
  system functions (`GetSysColor`, `SetWindowTheme`, `ScrollWindowEx`, etc.). The source
  builds for ARM64, but the hooks must be validated at runtime on ARM64. If a hook is
  unreliable, isolate it or fall back to the non-hook behaviour rather than blocking the
  whole port.
- **Registry view / preferences**: the app uses `HKCU\Software\AbstractSpoon\ToDoList`
  (`Core/ToDoList/ToDoList.cpp:483,1419`). The x86 build is redirected to
  `HKCU\Software\WOW6432Node\AbstractSpoon\ToDoList`; the native ARM64 build uses the
  native view, so registry-based settings would appear lost (first-run wizard) unless
  migrated or INI-based preferences are used. Installer/uninstall keys and the default
  `Program Files` location also differ; `TDLUninstall` is x86-only and out of scope.
- **Single instance / IPC**: the mutex GUID (`ToDoList.cpp:478`) and the `WM_COPYDATA`
  startup-option path (`ToDoList.cpp:854`) are shared with x86 builds. Mixed x86/ARM64
  instances should be tested; consider making the mutex architecture-specific or
  documenting that only one architecture should run at a time.
- **Plugins**: core works without plugins (core invariant 6), but the Core-solution
  extension DLLs (Gantt, Calendar, Kanban, Workload, Burndown, iCal, MLO, FMind,
  PlainText, GPExport, FtpStorage, MySpellCheck, TransText, RTFContentCtrl, EncryptDecrypt)
  need ARM64 configurations and the fixes above. Native plugins in `Plugins/` need ARM64
  builds of their native dependencies (for example WebView2 has ARM64 binaries); C++/CLI
  bridges are viable (verified) and C# AnyCPU plugins run on ARM64 .NET Framework 4.8.1.
  Plugin DLL architecture must match the exe.
- **Tools**: `TDLUpdate` and `ConvertRTFToHTML` need ARM64 builds if they are shipped;
  `TDLUninstall` and `TDLTransEdit` are out of scope.

## Proposed implementation phases

1. **Toolchain and build skeleton**
   - Install the MFC/ATL ARM64 component for the chosen toolset.
   - Add ARM64 configurations to `Interfaces`, `Shared`, `3rdParty`, `ToDoListLib`,
     `ToDoList` and `TDLTest`; add per-platform output directories; remove x86-only linker
     settings; fix manifests and `XPTabCtrl`.
   - Rebuild Detours and zlib for ARM64; make link paths platform-conditional.
   - Add a platform option to the build scripts.
   - Exit criterion: `ToDoList.exe` and `TDLTest.exe` link as ARM64 (`AA64`).
2. **64-bit correctness**
   - Fix the critical and high-severity items in section 3.
   - Compile with pointer-truncation warnings enabled; audit for remaining patterns
     (`GWL_WNDPROC`, `EDITSTREAM`, `(DWORD)` pointer casts, `SetItemData`/`GetItemData`,
     `SortItems`, `SetWindowLong`, handle arrays, `%08X` with pointers).
   - Run `TDLTest` as ARM64.
   - Exit criterion: ARM64 `TDLTest` passes.
3. **Runtime UI verification**
   - Startup, open tasklist, Preferences dialog, task tree/list sync and selection,
     comments editor (RTF read/write), dark mode Detours, Markdown preview/WebBrowser,
     zip/import/export, update check, assert log clean.
   - Exit criterion: interactive checklist on ARM64 passes.
4. **Extensions, plugins and packaging**
   - ARM64 Core extension DLLs, `Plugins/` native and C++/CLI projects, ARM64 VC/MFC
     redistributable deployment, installer/updater and release archive layout
     (see [GEN-015](GEN-015-release-archive-layout.md)).

## Risks and mitigations

| Risk | Mitigation |
|---|---|
| More 64-bit truncations than the audit found | Enable truncation warnings, run `TDLTest` and UI checks on ARM64, grep-audit pointer casts; fix incrementally with tests. |
| Detours ARM64 hooking is unstable or incompatible with an OS update | Test the hooks early; isolate them; provide a non-hook fallback for dark mode/scroll sync if needed. |
| Legacy WebBrowser/MSHTML or MSXML3 differs on ARM64 | Both are ARM64X on Windows 11 ARM64; verify Markdown preview, help/HTML export and tasklist XML I/O at runtime. |
| MFC/ATL ARM64 component missing for v143 | Install the component for the active v143/v145 toolset; alternatively pin the ARM64 build to 14.33 (which has full ARM64 MFC) while keeping x86 on v143. Document the prerequisite in `docs/BUILDING.md`. |
| Mixed x86/ARM64 installs share settings or fight over single-instance | Separate ARM64 output/install folder; document registry migration/INI; make single-instance architecture-aware. |
| Upstream merge burden from touching all project files | Prefer a shared `.props` or script to add the ARM64 platform; keep code fixes small and contained; record every divergence here. |
| Plugin architecture mismatch | Ship matched x86/ARM64 plugin sets; ensure plugin probing fails gracefully for the wrong architecture. |

## Test notes / verification checklist

- Build ARM64 Debug and Release (core + `TDLTest`) with no unexpected warnings.
- `TDLTest.exe` ARM64: all tests pass.
- Check PE machine types: `ToDoList.exe` and core DLLs are `AA64`; no x86 DLLs in the
  ARM64 output folder.
- Verify the manifest loads Common Controls v6 on ARM64 (no side-by-side error).
- Interactive checks: Preferences (tree pages), task tree/columns sync, comments editor
  RTF round-trip, dark mode, Markdown preview, zip import/export, update dialog; check
  `%TEMP%\ToDoList_asserts.log` does not grow.
- Regression: Win32 build and `TDLTest` still pass; x86 and ARM64 output folders do not
  overwrite each other.

## Files expected to change (when implemented)

- `Core/ToDoList_Core.sln` and the core `.vcxproj` files (possibly a shared platform
  `.props`); `Core/ToDoList/RES/*.manifest` and other manifests.
- `BuildFast.bat`, `BuildDebug.bat`, `BuildRelease.bat`, clean scripts; `docs/BUILDING.md`.
- `Core/3rdParty/XPTabCtrl.cpp`; Detours/zlib ARM64 build setup and link paths.
- `Core/Shared/*` and `Core/ToDoList/*` 64-bit fixes listed in section 3; extension DLL
  fixes; `Core/TDLUpdate/*` if shipped.
- `customized/index.md`, this document; `AGENTS.md` only if the documented build/test
  workflow changes.

## Open decisions

- Toolset for ARM64: install ARM64 MFC for `v143` (keeps VS 2022 compatibility) or move
  ARM64 to `v145` (VS 2026). Win32 can stay on `v143` during the transition.
- Output layout: separate `Unicode_Debug_ARM64`/`Unicode_Release_ARM64` folders or a
  `bin\<Platform>\...` layout; keep existing x86 paths unchanged.
- Whether ARM64 plugins and installer ship in the same release archive as x86 or as a
  separate ARM64 package (see [GEN-015](GEN-015-release-archive-layout.md)).
- Whether x86 and ARM64 builds share registry preferences (via explicit WOW64 view flags),
  migrate on first run, or stay separate.
- ARM64EC is **not** planned: the app and its plugins will be built as pure ARM64; there
  is no requirement to mix x64 code into the process.
