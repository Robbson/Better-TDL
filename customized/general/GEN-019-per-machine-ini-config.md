# GEN-019 — Per-machine INI configuration seeded from ToDoList.ini

**Status:** Done (Release built and runtime-verified; Debug compile verified, link blocked by a running instance)

Related: [GEN-016](GEN-016-split-config-files.md) (full split design; this is a simplified
first step), [GEN-010](GEN-010-shared-ini-session-state.md) (shared INI portability gaps),
[GEN-015](GEN-015-release-archive-layout.md) (release layout and resources packaging).

## Goal

Allow the same application folder (for example on a shared drive) to be launched from
different computers with independent configuration files, without implementing the full
three-store split from [GEN-016](GEN-016-split-config-files.md).

- On startup, if a machine-specific INI (`ToDoList-<computer-name>.ini`) does not exist
  but a base `ToDoList.ini` does, copy the base file to the machine-specific file and use
  it from then on.
- Later starts use only the machine-specific file and never modify `ToDoList.ini`.
- Ship a production default `ToDoList.ini` in the separate resources repository so the
  existing resource copy/build packaging delivers it with the application.

## Upstream starting point

- `CToDoListApp::GetDefaultIniPath()` chose between `<exe folder>\ToDoList.ini` and
  `%APPDATA%\Abstractspoon\ToDoList\ToDoList.ini` and returned that single base path
  (`Core/ToDoList/ToDoList.cpp`).
- `CToDoListApp::InitPreferences()` used the returned path directly for the default
  backend, and `SetPreferences()` set MFC's `m_pszProfileName` to it.
- The resources repository (`ToDoList_Resources`) is copied into `<build>\Resources` and
  into the release archive's `Resources` folder by the existing scripts; there was no
  default `ToDoList.ini` in it.

## Implementation

### Machine-specific INI resolution

`Core/ToDoList/ToDoList.cpp`:

- Added `GetMachineIniPath()` deriving `ToDoList-<machine-key>.ini` beside the base file,
  using `CTDLHomeFolder::GetMachineKey()` (sanitised `%COMPUTERNAME%`).
- Added `CopyIniFileForMachine()` to copy the base file only when the destination does not
  exist and its folder is writable.
- Reworked `CToDoListApp::GetDefaultIniPath()`:
  1. If a machine-specific file exists in the exe folder or `%APPDATA%`, use the newest
     one.
  2. Otherwise, if a base `ToDoList.ini` exists, copy it to the sibling machine-specific
     file and use that.
  3. If no base file exists, seed the machine-specific file from the shipped
     `<exe>\Resources\ToDoList.ini` default.
  4. If the base folder is read-only, try the `%APPDATA%` machine-specific path before
     falling back to the base file itself (legacy read-only behaviour).
  5. If nothing is available, keep the existing first-run path.
- Import/export preference dialogs default to the machine-specific filename.
- Explicit `-i <path>` and tasklist-adjacent INIs remain unchanged, preserving
  multi-instance isolation.

### Default production INI

Added `ToDoList.ini` to the root of `D:\Dev\windows\TDL\ToDoList_Resources` (separate
resources repository). It is based on the current Debug `ToDoList.ini` with:

- all `[FileStates]` / `[FileStates\...]` sections removed;
- session/state sections removed (`[Pos]`, `[MRU]`, `[HomeFolders]`, dialog folders,
  `[Settings]` open-file snapshot, `[FindTasks]` geometry, `[RemoteSettings]`, tracker and
  dialog geometry, user search state);
- absolute path values removed (`BackupLocation`, `ReminderSound`, `[Reminders]`
  `SoundFile`, tool paths); backup mode is left at its code default instead of the
  machine-specific full path.

The existing resource copy scripts deliver it as `Resources\ToDoList.ini`, where the new
startup seeding finds it on a fresh installation.

## Files touched

- `Core/ToDoList/ToDoList.cpp`
- `D:\Dev\windows\TDL\ToDoList_Resources\ToDoList.ini` (separate repository)
- `customized/general/GEN-019-per-machine-ini-config.md`
- `customized/index.md`
- `customized/general/GEN-016-split-config-files.md` (cross-reference)
- `docs/APPLICATION_STATE.md` (default INI selection note)

## Risks and notes

- The shipped `Resources\ToDoList.ini` is a foundation for new installations; it is not
  re-applied on later starts or during upgrades.
- A fresh production install that includes the default now starts with the default
  configuration and does not show the welcome wizard. Existing base/machine files keep
  their settings.
- Machine-specific names follow `%COMPUTERNAME%`; a computer rename creates a new file and
  leaves the old one behind.
- The split into separate general/session/machine-path stores remains the longer-term
  design in [GEN-016](GEN-016-split-config-files.md).

## Test notes

- Verified in a temp Release copy: base `ToDoList.ini` was copied to
  `ToDoList-ROB-MAGICBOOK.ini` on first start; base content and timestamp stayed
  unchanged.
- Verified a second start ignored changes made to the base file and kept the existing
  machine-specific values.
- Verified a fresh folder with no base file seeded the machine-specific file from
  `Resources\ToDoList.ini`.
