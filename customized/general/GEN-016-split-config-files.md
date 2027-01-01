# GEN-016 — Split configuration into portable general, per-PC session and machine-path files

**Status:** Proposed (analysis and design only; no implementation)

Related: [GEN-019](GEN-019-per-machine-ini-config.md) (simplified per-machine INI
implementation), [GEN-010](GEN-010-shared-ini-session-state.md) (sharing a single INI; portability
gaps), [GEN-013](GEN-013-ini-compatibility-migration.md) (safe INI migration), [GEN-002](GEN-002-quoted-ini-values.md)
(INI value quoting), [GEN-008](GEN-008-build-script-portability.md) and [GEN-015](GEN-015-release-archive-layout.md)
(packaging shipped files), [UI-016](../ui/UI-016-default-custom-toolbar.md) (code-defined
first-run defaults).

## Goal

Make application configuration shareable and reusable across machines by separating the
single `ToDoList.ini` into three logical stores:

1. **General (portable) config** — behavioural and appearance preferences that can be
   copied or synced between machines.
2. **Session state (per-PC)** — dynamic state such as `[FileStates\...]`, the window/session
   snapshot, MRU, recent folders and dialog geometry, stored per computer.
3. **Machine paths (per-PC)** — persistent path-valued preferences that are specific to a
   machine/installation and should not travel with the shared general config.

A further goal is to make the general config suitable as a **shipped production default
config**, completely free of session and machine-path data, so a first-run user can choose
between the original Abstract Spoon classic defaults and Better-TDL defaults.

This document records the analysis and a proposed design. No code has been changed.

## Verdict

The split is feasible and the core mechanism is already centralised in `CPreferences`, so
no task data, views or `.tdl` persistence have to change. However, it is a medium-sized
refactor rather than just deriving two extra filenames. The hard parts are:

- classifying mixed sections and path-valued keys into the right store;
- migrating an existing monolithic `ToDoList.ini` without losing or duplicating state;
- removing the many assumptions that there is exactly one preferences file;
- defining safe, cheap dynamic saving and concurrency behaviour;
- keeping shipped default presets in sync with code defaults and preferences migrations.

Recommended file names (all next to the base config file):

```text
ToDoList.ini                       portable general config
ToDoList-session-<pc-name>.ini     per-PC dynamic session state
ToDoList-paths-<pc-name>.ini       per-PC machine-specific paths
```

## Upstream starting point

### One global preferences store

- `CPreferences` exposes the whole preference API (`Core/Interfaces/Preferences.h:60-104`)
  and holds exactly one static section map, one dirty flag, one path and one refcount
  (`Core/Interfaces/Preferences.cpp:112-118`).
- `CPreferences::Initialise()` loads one INI; the constructor reloads it when the refcount
  reaches zero, and the destructor flushes the whole file when the refcount reaches zero
  (`Preferences.cpp:138-190`, `229-275`).
- `SaveInternal()` rebuilds the entire file, writes `[AppVer]`, sorts sections/entries,
  creates a timestamped backup and rewrites the file as UTF-16
  (`Preferences.cpp:326-408`). `CullIniBackups()` is built around one path
  (`Preferences.cpp:282-291`).
- Section enumeration/deletion/existence all operate on the one map
  (`Preferences.cpp:802-939`).

### Backend selection and first run

- `GetDefaultIniPath()` chooses between `<exe>\ToDoList.ini` and
  `%APPDATA%\Abstractspoon\ToDoList\ToDoList.ini`, preferring the more recently modified
  file when both exist (`Core/ToDoList/ToDoList.cpp:878-935`).
- `ValidateIniPath()` also permits using an **existing** INI file in a non-writable folder
  (for example `Program Files`), even though creating new files there would fail
  (`ToDoList.cpp:937-973`).
- `InitPreferences()` handles `-i <path>`, a tasklist-adjacent INI of the same name, the
  default INI path, and the registry fallback (`ToDoList.cpp:1270-1455`,
  `1462-1502`). `SetPreferences()` sets MFC's `m_pszProfileName` to the INI path
  (`ToDoList.cpp:1470-1474`).
- First run is currently "no usable INI and no HKCU key"
  (`ToDoList.cpp:1332-1333`). `CTDLWelcomeWizard` asks about sharing tasklists, INI vs
  registry, columns and sample tasklist (`Core/ToDoList/TDLWelcomeWizard.cpp:38-47`,
  `73-115`), then `CPreferencesDlg().SavePreferences(prefs, PREFSKEY)` writes code-defined
  defaults (`ToDoList.cpp:1391-1431`).

### What is stored where today

`docs/APPLICATION_STATE.md` describes the current mix of durable preferences and session
snapshot. Key points relevant to splitting:

- `SaveSettings()` writes `[Pos]`, `[Settings]` (window/session snapshot, open tasklists,
  view/bar visibility), `[MRU]`, `[QuickFind]`, `[KeyboardShortcuts]`, `[UIExtensions]` and
  `[ContentControls]` (`ToDoListWnd.cpp:2665-2749`).
- Per-tasklist UI state is written to `[FileStates\...]` when controls are destroyed or
  reloaded and flushed with the whole file (`docs/APPLICATION_STATE.md` §4.3-4.5).
- The overall write timing is buffered: `CPreferencesDlg` holds a long-lived `CPreferences`
  member, so writes are usually flushed on `ResetPrefs()` or at exit, not when the write
  call returns (`docs/APPLICATION_STATE.md` §3-4).
- A normal close snapshots the session in `DoExit()`; a crash loses unflushed changes
  (`docs/APPLICATION_STATE.md` §4.3, §4.6).

### Current path portability

[GEN-010](GEN-010-shared-ini-session-state.md) already catalogues machine-specific values
still stored as raw paths: tools, `PathToStickies`, user-selected themes, spell-checker
engine, reminder sounds, file-dialog last folders, import/export/print/transform/analysis
folders, remote upload/download folders, absolute backup folders, and window position.
Some paths are already relativised (language file, home-folder-relative session/MRU, some
export/stylesheets, dictionary paths), so a machine-path store only needs the values that
remain machine-bound.

Also note that in the current code `CPreferences::KeyFromFile()` defaults to
**filename-only** keys (`Preferences.h:104`), and `CToDoCtrl::GetPreferencesKey()` passes
no second argument (`ToDoCtrl.cpp:8801-8828`). `[FileStates\...]` is therefore keyed by
file name, not full path (see [GEN-010](GEN-010-shared-ini-session-state.md)); two
different tasklists with the same file name share one state entry. `docs/APPLICATION_STATE.md`
describes the key as path-based; that description should be corrected during
implementation. Also, naming conventions cannot be trusted for routing:
`CToDoCtrl::SaveDefaultRecurrence()`/`LoadDefaultRecurrence()` write/read the global
`[DefaultRecurrence]` section rather than `GetPreferencesKey()`
(`Core/ToDoList/ToDoCtrl.cpp:8830-8848`).

## Why the split is tractable

- All core preference access goes through `CPreferences`/`IPreferences`; plugins receive
  `IPreferences*`, so routing can stay internal and existing plugin calls keep working.
- The INI parsing, quoting, formatting, backup and UTF-16 write helpers can be reused per
  store (`Preferences.cpp:975-1011`, `326-408`).
- Session state is already concentrated in recognisable sections, and `[FileStates\...]`
  dominates the session data.
- Splitting out `[FileStates\...]` has an immediate performance benefit: saving general
  preferences no longer rewrites the potentially large per-tasklist state, and saving
  session state no longer rewrites general config.

## Proposed store model

Introduce a per-store structure inside `CPreferences` (or a helper used by it), keeping the
public `CPreferences` and `IPreferences` APIs unchanged:

| Store | Path | Contents | Flush/dirty behaviour |
|---|---|---|---|
| General | `<base>.ini` (`ToDoList.ini`) | portable preferences, appearance, shortcuts, saved searches, importer/exporter options | rare changes, existing save/backup semantics |
| Session | `<base>-session-<pc>.ini` | `[FileStates\...]`, window/session snapshot, MRU, recent paths, dialog geometry, transient extension state | separate dirty flag; can save independently and more often |
| Machine paths | `<base>-paths-<pc>.ini` | persistent path-valued settings that are machine/installation-specific | rare changes; separate dirty flag and backup policy |

The core mechanics that must change:

1. **Routing**: map `(section, entry)` to a store. Read from the classified store, with a
   defined precedence if the same key exists in several stores (for example session >
   machine-paths > general), or delete stale copies from other stores on write. Writes go
   to exactly one store and mark only that store dirty.
2. **Per-store state**: path, section map, dirty flag and optional backup/cull state.
   `Save()` flushes all dirty stores (preserving current semantics); a new
   `SaveSession()` (and possibly `SaveGeneral()`/`SaveMachinePaths()`) flushes selected
   stores.
3. **Cross-store operations**: `HasProfileSection()`, `GetProfileSectionNames()` and
   `DeleteProfileEntry()`/`DeleteProfileSection()` must cover all stores (union with
   deduplication for enumeration; delete in all stores so a stale lower-priority copy
   cannot reappear). Sub-section deletion (`bIncSubSections`) must behave consistently.
4. **Refcount semantics**: `CPreferencesDlg` keeps a `CPreferences` alive for the whole
   session, so the existing reload/flush-on-refcount-zero behaviour still applies. When
   the last reference is released, flush all dirty stores; a failed flush should keep the
   affected store dirty (as the current single-store code retries by restoring the
   refcount, `Preferences.cpp:183-189`).
5. **Registry backend**: either keep registry mode as one logical store initially (simplest
   and preserves existing registry behaviour) or map stores to subkeys. The INI split is
   the primary goal; registry import/export must still be defined if registry mode remains
   single-store.
6. **Path assumptions to update**: `CPreferences::GetPath()` currently has one path and is
   used by the About dialog (`TDLAboutDlg.cpp:85-91`), the Cleanup INI Preferences dialog
   (`TDLCleanupIniPreferencesDlg.cpp:40`, `244`), preference migration backup
   (`ToDoList.cpp:1593-1605`) and backup culling. Add `GetPaths()`/`GetStorePath()` and
   update these consumers to display/backup/operate on all applicable stores.

## Classification: the real implementation work

Section-only routing is not sufficient because several sections mix portable settings,
session geometry and machine paths.

Observed examples:

| Section | Mixed contents |
|---|---|
| `[Preferences]` | portable behaviour/appearance plus paths: `ExportFolderPath`, `SaveExportStylesheet`, `PathToStickies`, `MarkdownStyleFile`, `UIThemeFile`, `DueTasksStylesheet`, `BackupLocation`, task-default icon/sound paths (`PreferencesFile2Page.cpp:313-314`, `PreferencesGenPage.cpp:357`, `PreferencesUIPage.cpp:340`, `PreferencesMarkdownPage.cpp:118`, `PreferencesFilePage.cpp:240`, `PreferencesTaskDefPage.cpp:242-246`, `289`, `301`) |
| `[FindTasks]` | saved searches under `FindTasks\\Searches` (`ToDoList.cpp:1559`) are portable user config; dialog position/size/options (`TDLFindTasksDlg.cpp:436-511`, `1179-1206`) are session state |
| `[Tools]`, `[SpellChecker]`, `[Reminders]` | option values vs `Path`/`IconPath`, `EnginePath`/dictionary paths, `SoundFile` (`PreferencesToolPage.cpp:1074-1075`, `SpellCheckDlg.cpp:572`, `587`, `PreferencesTaskPage.cpp:332`) |
| `[OpenFileDialog]`, `[SaveFileDialog]` | last-folder cache per dialog title (`Core/Shared/EnFileDialog.cpp:153-155`, `192-194`, `200-203`) — machine/session state, not portable config |
| `[Settings]` | mostly session/UI layout (`SaveSettings()`), including `LastFileN`/`LastActiveFile`; contains preference-like toggles too |
| Import/export/print/transform/analysis dialogs | last folders/paths alongside style options (`TDLImportDialog.cpp:179`, `436`, `TDLExportDlg.cpp:579-583`, `TDLPrintDialog.cpp:362`, `TDLTransformDialog.cpp:73`, `TDLAnalyseLoggedTimeDlg.cpp:277`) |
| `[RemoteSettings\... ]`, `[LocalSettings\...]` | server-keyed last upload/download folders (`Core/Shared/RemoteFile.cpp:434`, `617`, `668`, `738`) |
| `[FileStates\...]` | per-tasklist UI state, including nested `\Reminders`, `\UIExtensions`, `\TaskTree`, etc. (`ToDoCtrl.cpp:8801-8828`, `docs/APPLICATION_STATE.md` §5) |
| `[DefaultRecurrence]` | written globally despite the `GetPreferencesKey()` naming (`ToDoCtrl.cpp:8830-8848`) |

Unknown/plugin sections need a deterministic default. General (portable) is the safest
default, but plugin-written paths under arbitrary sections will stay in general unless the
plugin contract or classifier is extended.

Recommended classification mechanism:

- One explicit classifier function/table with section-prefix rules for the clear cases
  (`FileStates\*`, `Settings`, `Pos`, `MRU`, `QuickFind`, `TimeTracker`, dialog
  last-folder sections) and an explicit allowlist of path-valued entries in mixed
  sections.
- Default unknown keys to General.
- Treat adding a new path-valued preference as requiring a classifier entry and a test.
- Longer term, migrate path-valued entries into a dedicated `[Paths]` section so the whole
  section can be routed, with backward-compatible read fallback and migration from
  `[Preferences]`/mixed sections.

## File naming, location and naming traps

- **PC name**: `%COMPUTERNAME%` is the NetBIOS name (length-limited and mutable); a
  computer rename creates a new session file and orphans the old one. Sanitize invalid
  filename characters, normalise case, and consider a stable machine identifier or short
  hash if rename stability matters.
- **Multiple users on a portable install**: `%APPDATA%` is per-user, but an app-folder
  portable installation shared by users on the same PC would share
  `ToDoList-session-<pc>.ini`. Consider adding the user name or using a per-user state
  directory when the base config is in a shared folder.
- **Same directory vs local state**: deriving sibling files next to the base INI keeps the
  portable model. If the base folder is read-only (existing INI allowed by
  `ValidateIniPath()`), creating sibling files will fail; provide a fallback (for example
  `%LOCALAPPDATA%`/`%APPDATA%` for session/paths) or degrade to keeping those sections in
  the base file. If the folder is synced/roamed, per-PC filenames prevent cross-machine
  collisions; `%LOCALAPPDATA%` may be more appropriate for session state if it should
  never roam.
- **`GetDefaultIniPath()` newest-wins rule**: once session changes no longer update the
  base INI's modification time, choosing between exe-folder and `%APPDATA%` copies by the
  base file's mtime can become misleading or flip location. Resolve the base location once
  and keep its sibling stores together; define what happens if split files exist only for
  one candidate location.
- **Custom modes**: decide whether `-i <path>` and tasklist-adjacent INIs derive sibling
  names from that base path (for example `MyPrefs-session-<pc>.ini`), or disable splitting
  in those modes. Multi-instance semantics must be preserved.

## Migration and backward compatibility

If the split is introduced over an existing installation:

- On first run, load the legacy `ToDoList.ini`, partition sections/entries into the three
  stores, back up the original, and write the new files. Remove moved entries/sections from
  the legacy general file (or create a migration marker and stop reading it as a fallback)
  so that a later deletion in the owning store cannot resurrect a stale value from the
  general file.
- Order the split relative to `UpgradePreferences()` and
  `MigrateLegacySearchRuleAttributes()` (`ToDoList.cpp:1555-1719`). Those migrations read
  and write keys across `MRU`, `Settings` and `FindTasks\Searches`, so either migrate
  first and then split, or run upgrades against the merged view before saving the stores.
  `MigrateLegacySearchRuleAttributes()` currently backs up only `CPreferences::GetPath()`
  (`ToDoList.cpp:1593-1605`).
- Missing session/machine files are normal and must not cause errors. A corrupt secondary
  file should not block startup the way a bad main INI does (`ToDoList.cpp:1336-1343`);
  log and fall back/rename the bad file. The main general file can retain a schema/version
  marker (`[AppVer]` or an explicit config schema version).
- Consider downgrade compatibility: older versions only read `ToDoList.ini` and will not
  see session/paths stored elsewhere, and may overwrite the general file. If general config
  must remain self-contained for old versions, define what older clients see.
- Registry `<->` INI preference import/export currently operates on one INI
  (`ToDoList.cpp:1813-1869`, `1876-1934`). Decide whether import/export merges/splits the
  stores or targets the general store only.
- Audit direct MFC profile writes that bypass `CPreferences`: `CEnFileDialog` falls back to
  `AfxGetApp()->GetProfileString`/`WriteProfileString` when no `IPreferences` is passed
  (`Core/Shared/EnFileDialog.cpp:152-155`, `191-194`), and `SetPreferences()` sets
  `m_pszProfileName` to the base INI (`ToDoList.cpp:1470-1474`). Any moved section touched
  this way would still go to the base file and bypass the in-memory map.

## Dynamic saving and concurrency

The split is what makes dynamic session saving practical: a per-store dirty flag and
`SaveSession()` can rewrite only the session file when `FileStates` or session state
changes, leaving general config untouched.

Remaining caveats:

- `SaveInternal()` still rewrites the whole file. `FileStates` can be large; frequent
  session saves remain whole-file writes of the session file. Call `SaveSession()` at
  sensible points (tasklist close/tab switch, debounced timer), not on every scroll or
  size event. Per-tasklist session files or incremental writing are only worth it if the
  whole-session file cost becomes dominant.
- Frequent writes with the current timestamped-backup policy
  (`Preferences.cpp:392-393`) would create many copies. Session files likely want a
  lighter policy (atomic temp-file + replace, fewer backups) and `CullIniBackups()` must
  be extended per store.
- The existing whole-file flush already makes concurrent writers unsafe (last flush wins;
  see `docs/APPLICATION_STATE.md` §7). Dynamic session writes increase the chance of two
  instances overwriting each other's `FileStates`. The per-PC session file does not
  distinguish multiple instances; existing `-i`/tasklist-adjacent multi-instance remains
  the isolation mechanism, or locking/merge/per-instance suffixes are needed.
- Moving encoded storage credentials and recent local paths out of general config is a
  privacy benefit: they no longer travel when general config is shared.

## General config as a shipped default preset

Once general config is clean of session and machine-path data, it can be shipped as a
production default configuration and used on first run.

### Why the split enables this

A shipped preset (`ToDoList.ini` template) can contain only portable general preferences:
no `[FileStates\...]`, no window/session snapshot, no MRU, no recent dialog folders and no
absolute machine paths. That makes one general file reusable on any fresh PC and allows
first-run setup to offer a choice of preset:

- **Abstract Spoon classic defaults** — the upstream original behaviour.
- **Better-TDL defaults** — the customized product defaults.

The user chooses on first run only; existing installations and upgraded configs keep
their existing values. Because the preset contains no state, it is also safe to offer a
later "reset general config to preset" action without losing session state or paths.

### Current first-run/default mechanics

- First run currently means no usable INI **and** no registry key
  (`ToDoList.cpp:1332-1333`); the wizard (`CTDLWelcomeWizard`) collects choices and
  `CPreferencesDlg().SavePreferences(prefs, PREFSKEY)` writes defaults
  (`ToDoList.cpp:1391-1431`). `UpgradePreferences()` also calls `SavePreferences()` at the
  end (`ToDoList.cpp:1718`).
- Defaults are not defined in one place: some are `GetProfile*` defaults in preference
  pages, some are seeded by page load (for example the custom toolbar default in
  `PreferencesUICustomToolbarPage.cpp:84-140`, changed by
  [UI-016](../ui/UI-016-default-custom-toolbar.md)), and some are runtime-computed paths.
  That matters for "classic vs Better-TDL": if current code defaults are Better-TDL, a
  sparse classic preset must explicitly override every modified default (for example
  `[CustomToolbar]` buttons plus `FirstTime=0`) or classic mode will not reproduce
  upstream defaults. Conversely, if code defaults remain upstream, a sparse Better-TDL
  preset must list all Better-TDL overrides.

### Proposed preset design

- Store two preset definitions in the production build, for example under
  `Resources/Config/` as INI files (`ToDoList-classic.ini` and
  `ToDoList-better-tdl.ini`), packaged by the release layout
  ([GEN-008](GEN-008-build-script-portability.md), [GEN-015](GEN-015-release-archive-layout.md)).
  Alternatively keep the definitions in code and write the same sections; INI presets are
  easier to review and compare against a reference `ToDoList.ini`, but they must be
  versioned and validated like the preferences schema.
- Define whether presets are **sparse overrides** (only keys that differ; missing keys use
  current code defaults) or **complete snapshots**. Sparse overrides stay valid longer
  when new preferences are added; complete snapshots are easier to audit but become stale
  after upgrades. Either way, add a preset schema/version marker and tests that catch
  keys removed/renamed upstream.
- Add the choice to first-run setup, either as a new `CTDLWelcomeWizard` page or a group on
  `CTDLWelcomePage1` (`TDLWelcomeWizard.cpp:38-47`, `73-115`). Default to Better-TDL for
  the Better-TDL build; preserve the existing share-tasklists, INI/registry, column and
  sample-tasklist choices.
- Apply the selected preset to the active backend: for INI, seed/copy the general config
  path before opening the session; for registry, write the preset keys through the
  preferences API (not by copying an INI over the registry key). Do not apply a preset on
  every start or during ordinary upgrades.
- Validate presets mechanically: only general-owned sections/entries; no `[FileStates\...]`,
  `[Settings]` session snapshot, `[MRU]`, dialog last folders, or path-valued keys with
  absolute paths; all values must obey the quote rules from
  [GEN-002](GEN-002-quoted-ini-values.md).
- First-run detection must be based on the absence of the **general** config (and/or an
  explicit "profile initialised" marker), not on the absence of all files: an existing
  session or machine-paths file alone must not be mistaken for an existing general
  profile, and deleting a stray session file must not reset the user's general config.
  Existing session/machine files are left untouched when a preset is chosen.
- Installing into a read-only folder is fine for presets because they are read-only
  inputs and the user config is written to the normal writable location; resolve preset
  files from the application folder/resources, not from a writable user path.
- Localization: user-visible strings embedded in presets (if any) must follow the normal
  localization mechanism; most preference values are numeric/enums and need no
  translation.
- Future follow-up (not required for first run): a command to reload/reset general config
  from either preset while preserving session and machine paths.

## Risks and limits

- **State loss during migration**: partitioning a large legacy INI and rewriting multiple
  files is riskier than one-file saves; keep an explicit pre-migration copy (see
  [GEN-013](GEN-013-ini-compatibility-migration.md)) and test interrupted migration.
- **Stale duplicate keys**: the same key present in both the legacy/general file and a new
  store can shadow or resurrect values unless migration removes moved keys or precedence
  and deletes are implemented carefully.
- **Classification drift**: a new path-valued preference that is not added to the
  classifier travels in portable config; a new session key without a rule pollutes the
  general file. Keep classification central and tested.
- **Plugin/extension writes**: `IPreferences*` gives plugins no store hint; their paths
  will default to general unless they use known sections/path keys or the plugin contract
  is extended.
- **PC rename and multi-user collisions**: computer-name files orphan on rename and can
  collide if a portable folder is shared by users on one PC.
- **Read-only/locked installations**: sibling creation may fail even though the existing
  base INI is usable; a fallback location is required.
- **Multi-instance writers**: split files reduce accidental cross-store collisions but do
  not make concurrent session writes safe.
- **Preset drift**: code defaults changed in customized pages (such as
  [UI-016](../ui/UI-016-default-custom-toolbar.md)) can silently make one preset differ
  from expectations; compare presets against generated defaults in tests.

## Suggested implementation stages

1. **Router + session store**: refactor `CPreferences` to per-store maps/dirty flags with
   a classifier; route `FileStates\*` and clearly session-only sections to
   `ToDoList-session-<pc>.ini`; keep legacy single-file loading and migration. This
   delivers the biggest win (portable general config and cheap dynamic state saves) with
   the least classification risk.
2. **Machine-path store**: add the third store with the explicit path classifier/migration,
   update `GetPath()` consumers, backups, Cleanup/About dialogs, import/export and
   read-only fallback.
3. **Dynamic-save policy**: add `SaveSession()`/debounced calls, per-store backup/atomic
   write policy, concurrency guidance.
4. **Shipped default presets**: add classic and Better-TDL preset files/definitions,
   first-run wizard choice and validation tests. Can begin after stage 1/2 once general
   config is clean, but should not ship before migration and classification are stable.

## Tests and verification notes

- Unit tests in `Core/TDLTest/PreferencesTest.cpp` currently call
  `CPreferences::Initialise(sIniPath, TRUE)` and `Release()` assuming one file; add cases
  for multi-store routing, read precedence, union section enumeration, deletes across
  stores, `SaveSession()` only flushing the session store, migration from a monolithic
  INI, missing/corrupt secondary files, backup/cull per store, and read-only fallback.
- Manual/integration checks:
  - Split an existing `ToDoList.ini`; verify all general, session and path values survive
    and no duplicate/stale entries remain in the general file.
  - Copy/sync only the general config to another PC; verify no `FileStates`, session,
    MRU, or absolute machine paths travel, and the app starts cleanly with fresh session
    files named for that PC.
  - Confirm `[FileStates\...]` keys survive closing/reopening tasklists and that dynamic
    saves rewrite only the session file.
  - Rename a PC (or use two PCs) and verify old per-PC files are ignored rather than mixed.
  - Start with no config and choose each preset; verify defaults differ as intended, the
    welcome wizard's other choices still work, and registry mode applies the same preset.
  - Start with existing general/session files; verify no first-run prompt appears and
    presets/migrations do not overwrite user settings.
  - Check the Cleanup INI Preferences dialog deletes `FileStates`/MRU/settings across
    stores and backs up all relevant files.

## Evidence and files

| Topic | Source |
|---|---|
| Single static map/dirty/path/refcount | `Core/Interfaces/Preferences.cpp:112-118`, `Core/Interfaces/Preferences.h:106-113` |
| Load/flush refcount, whole-file save/backup | `Core/Interfaces/Preferences.cpp:138-190`, `282-291`, `307-408` |
| Section enumeration/delete/has | `Core/Interfaces/Preferences.cpp:802-939` |
| `KeyFromFile` filename-only and `FileStates` key | `Core/Interfaces/Preferences.h:104`, `Core/ToDoList/ToDoCtrl.cpp:8801-8828` |
| Global `DefaultRecurrence` section | `Core/ToDoList/ToDoCtrl.cpp:8830-8848` |
| Default INI selection / read-only existing INI | `Core/ToDoList/ToDoList.cpp:878-973` |
| InitPreferences / backend selection / first run | `Core/ToDoList/ToDoList.cpp:1270-1502` |
| Migration and search-rule backup | `Core/ToDoList/ToDoList.cpp:1555-1719` |
| Registry preference import/export | `Core/ToDoList/ToDoList.cpp:1813-1934` |
| Session snapshot keys and save | `Core/ToDoList/ToDoListWnd.cpp:2665-2749` |
| Cleanup dialog single-path assumptions | `Core/ToDoList/TDLCleanupIniPreferencesDlg.cpp:40`, `76-131`, `244` |
| Welcome wizard and default seeding | `Core/ToDoList/TDLWelcomeWizard.cpp:38-115`, `Core/ToDoList/ToDoList.cpp:1382-1455` |
| Path-valued preferences | [GEN-010](GEN-010-shared-ini-session-state.md) table; page writers listed above |
| Open/Save dialog last-folder cache | `Core/Shared/EnFileDialog.cpp:152-155`, `191-203` |
| Mixed `FindTasks` searches vs geometry | `Core/ToDoList/ToDoList.cpp:1559`, `Core/ToDoList/TDLFindTasksDlg.cpp:436-511`, `1179-1206` |
| Custom toolbar default seeding | `Core/ToDoList/PreferencesUICustomToolbarPage.cpp:84-140`, [UI-016](../ui/UI-016-default-custom-toolbar.md) |
| Current application-state analysis | [APPLICATION_STATE.md](../../docs/APPLICATION_STATE.md) |
