# UI-024: Dark mode, Windows dark style integration and colour theming

Status: **In progress** (analysis, design, Windows dark chrome prototype and a dark UI
theme starter: `ThemeDark.xml`, per-mode theme selection, first-run dark snapshot seeding
and contrast-aware tab/header text; tasklist and comments editor colour overrides are
implemented in [UI-026](UI-026-tasklist-and-comments-colours.md); configurable palette,
scope toggles and full colour theming not implemented)

## Goal

Make dark mode a coherent, discoverable and configurable part of the UI instead of a
hook-only mode with hidden colour semantics:

- Integrate with the Windows dark app style when TDL dark mode is enabled, so the
  title bar, menus and standard controls match TDL's dark client area.
- Consolidate all colour-related settings (tasklist colours, UI theme, dark palette and
  dark-mode scope) on one dedicated **Colour Theme** Preferences page, with clear notes
  about what affects what and which parts of the app a setting changes.
- Make the hard-coded dark background/chrome palette configurable.
- Close the snapshot/ergonomics gaps in the current per-mode colour storage.
- Minimum interim improvement: in the existing Preferences dialog, show which settings
  have separate dark-mode values and which are ignored in dark mode.

No behaviour changes are proposed for the current per-mode colour key list itself; it
stays the fixed set implemented in `Core/ToDoList/TDCDarkMode.cpp`.

## Current implementation

### Hook-based dark mode

Dark mode is a process-wide Win32 hook, not a second UI:

- `CDarkMode::Enable()` (`Core/Shared/DarkMode.cpp:152-`) Detours `GetSysColor`,
  `GetSysColorBrush`, `CallWindowProc`, `DefWindowProc` and the UxTheme APIs and remaps
  system colour indices to hard-coded constants (`Core/Shared/DarkMode.h:12-13`,
  `Core/Shared/DarkMode.cpp:37-43`).
- `CDarkMode::IsEnabled()` is detected by comparing the system colours against
  `DM_3DFACE`/`DM_WINDOW` (`Core/Shared/DarkMode.h:22-25`).
- The mode is read at startup from `[Preferences] DarkMode` (`CToDoListApp::InitDarkMode`,
  `Core/ToDoList/ToDoList.cpp:1730-1746`; `CTDCDarkMode::Initialize`,
  `Core/ToDoList/TDCDarkMode.cpp:106-127`), falling back to the `-darkmode` command-line
  switch on first run.
- **Tools > Toggle Dark Mode** only writes the flag and prompts for a restart
  (`Core/ToDoList/ToDoList.cpp:1748-1786`); the prompt says only
  "Dark Mode will be updated next time you restart ToDoList…"
  (`Core/ToDoList/ToDoList.rc:5135-5136`).
- `CTDCDarkMode::Release()` runs in `CToDoListWnd::OnNcDestroy`
  (`Core/ToDoList/ToDoListWnd.cpp:10846`).

### Per-mode preference swapping

Most preferences are shared between light and dark mode. Only a fixed list of
tasklist colour preferences is kept separately:

- On clean exit the active values are copied into `[DarkMode\Colors]` with a `DM_`
  (dark) or `LM_` (light) prefix (`SaveColors`, `TDCDarkMode.cpp:155-172`).
- On startup the matching prefixed set is copied back into `[Preferences]` /
  `[Preferences\Colors]` (`RestoreColors`, `TDCDarkMode.cpp:174-193`, followed by
  `CPreferences::Save()` at `:192`).
- The normal preference keys therefore always hold the active mode's values, and the
  other mode's snapshot lives in `[DarkMode\Colors]`.
- The swapped keys are `NUMERICPREFS` (`TDCDarkMode.cpp:44-63`), `COLORPREFS`
  (`:75-89`) and the arrays `PriorityColors`, `PriorityScheme`, `AttribColors`
  (`:95-100`):

| Source | Keys |
|---|---|
| `[Preferences]` numerics | `PriorityColorOption`, `TextColorOption`, `ColorAttribute`, `ColorTaskBackground`, `ColorPriority`, `SpecifyGridColor`, `SpecifyDoneColor`, `SpecifyStartColor`, `SpecifyStartTodayColor`, `SpecifyDueColor`, `SpecifyDueTodayColor`, `HLSColorGradient`, `AlternateLineColor`, `FlaggedColor`, `ReferenceColor`, `SpecifyGroupHeaderBkgndColor` |
| `[Preferences\Colors]` values | `Gridlines`, `TaskDone`, `TaskStart`, `TaskStartToday`, `TaskDue`, `TaskDueToday`, `AlternateLines`, `Flagged`, `Reference`, `GroupHeaderBkgnd`, `PriorityLow`, `PriorityHigh` |
| `[Preferences\Colors]` arrays | `PriorityColors`, `PriorityScheme`, `AttribColors` |

These are exactly the colour-related settings of the
**User Interface > Theme and Colours** page
(`Core/ToDoList/PreferencesUITasklistColorsPage.cpp:980-1090` load,
`:1148-1209` save; page title `Core/ToDoList/ToDoList.rc:4419`). Fonts were split onto a
separate **User Interface > Fonts** page (`CPreferencesUIFontsPage`) by
[UI-027](UI-027-preferences-fonts-and-theme-colours-pages.md).

Each mode has its own defaults for the swapped keys (`NUMERICPREFS`/`COLORPREFS`
`[LM_DEFAULT]` vs `[DM_DEFAULT]` columns); for example `ColorTaskBackground` defaults
`FALSE` in light and `TRUE` in dark.

### Who decides the base background colour

The default base background is still hard-coded, but the tasklist background/text and the
comments editor background/text can now be overridden per mode in **Theme and Colours**
(see [UI-026](UI-026-tasklist-and-comments-colours.md)). With no override, the "not so
dark grey" used by the task tree, the text editor and most controls is the hard-coded
constant:

- `DM_WINDOW = RGB(63, 64, 65)` (`Core/Shared/DarkMode.h:13`), returned for
  `COLOR_WINDOW` (`Core/Shared/DarkMode.cpp:1207-1217`) and used directly for edit
  backgrounds (`WM_CTLCOLOREDIT`, `DarkMode.cpp:1284-1295`). Task tree/list rows query
  `GetSysColor(COLOR_WINDOW)` (`Core/ToDoList/TDLTaskCtrlBase.cpp:2804`, `:2879`,
  `:2914`, `:4693`), and the comments/text editor uses the system window colour when
  editable (`Core/ToDoList/TDLSimpleTextContentCtrl.cpp:396`; same pattern in
  `Core/RTFContentCtrl/RulerRichEditCtrl.cpp:1511`).
- `DM_3DFACE = RGB(119, 120, 121)` (`Core/Shared/DarkMode.h:12`), returned for
  `COLOR_3DFACE`, used for dialogs, buttons/static backgrounds, disabled edits, tab
  panes and read-only text backgrounds.
- Other dark chrome colours are hard-coded too: `DM_WINDOWTEXT`,
  `DM_HIGHLIGHT`, `DM_HIGHLIGHTTEXT`, `DM_HOTLIGHT`, `DM_DISABLEDSTATICTEXT`,
  `DM_DISABLEDEDITTEXT` (`DarkMode.cpp:37-43`).

The UI theme XML (`CUIThemeFile`/`UITHEME`, `APPBACKDARK`/`APPBACKLIGHT`/`APPTEXT`) now
applies in dark mode too (see "Dark UI themes" below):
`CPreferencesUITasklistColorsPage::GetUITheme()` returns the selected theme in both modes,
defaulting to `ThemeDark.xml` in dark mode (`PreferencesUITasklistColorsPage.cpp:449-456`,
`:902-905`). Standard controls and dialogs still use the `DM_*` constants via the colour
hooks, so the theme only recolours TDL-drawn chrome; the base client/control background
remains hard-coded unless a theme colour is used by TDL painting.

### Dark UI themes

The UI theme (`CUIThemeFile`/`UITHEME`) is now applied in both light and dark mode and
stored per mode:

- `CPreferencesUITasklistColorsPage::GetUITheme()` no longer returns empty in dark mode
  (`Core/ToDoList/PreferencesUITasklistColorsPage.cpp:449-456`), and the theme controls
  stay enabled whenever visual styles are active (`:271-280`).
- `UseUITheme` and `UIThemeFile` are part of the per-mode swap in
  `CTDCDarkMode` (`Core/ToDoList/TDCDarkMode.cpp:44-117` `NUMERICPREFS`/`STRINGPREFS`).
  Light defaults to `ThemeBlue.xml`, dark to `ThemeDark.xml`.
- On the first dark-mode session `CTDCDarkMode::Initialize` snapshots the existing light
  values as `LM_*` in `[DarkMode\Colors]` before restoring the `DM_*` defaults, so light
  customisations are preserved and dark mode no longer inherits light colours
  (`Core/ToDoList/TDCDarkMode.cpp:146-170`).
- `ThemeDark.xml` (resources repository, `Themes/`) reproduces the dark chrome palette
  currently produced by the `DM_*`/`GetSysColor` hook fallback: background, toolbar,
  status bar and tab bar `RGB(119,120,121)`; hot/background `RGB(63,64,65)`; text
  `RGB(253,254,255)`; today `RGB(255,145,0)`; weekend `RGB(203,204,204)` and
  non-working hours `RGB(216,216,217)`.
- Missing `APPTEXT`/`STATUSBARTEXT` in a theme XML now fall back to
  `GraphicsMisc::GetBestTextColor()` of the background
  (`Core/Interfaces/UIThemeFile.cpp:150-161`), so a light theme selected in dark mode
  (and vice versa) keeps readable text.
- Tab text, selected-tab custom-colour text and the close button use
  `GetBestTextColor(m_crBkgnd)` instead of the unremapped `COLOR_BTNTEXT`
  (`Core/Shared/TabCtrlEx.cpp:452-455`, `:529-532`, `:596`); the column-header context
  text uses `COLOR_WINDOWTEXT` (`Core/ToDoList/TDLTaskCtrlBase.cpp:4216`).

### Windows system dark style integration

Windows' dark app style is opt-in per process/application; Windows does not theme
classic Win32/MFC apps automatically:

- Title bar / frame: `DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, ...)`.
- Menus, scrollbars, common controls and system dialogs: undocumented uxtheme app-mode
  opt-in (`SetPreferredAppMode`, `AllowDarkModeForWindow`) or dark theme names
  (`DarkMode_Explorer`, `DarkMode_ItemsView`).

The 2027-01-01 prototype now calls the uxtheme app-mode opt-in and applies the DWM dark
caption attribute (`Core/Shared/DarkMode.cpp:229`, `SetWindowsDarkAppMode` and
`ApplyDarkTitleBar`); see "Prototype findings" below. The classic menu bar strip is still
not themed. `GraphicsMisc::DwmSetWindowAttributeEx` remains used only for force-iconic,
disallow-peek and flip3d policy (`Core/Shared/GraphicsMisc.cpp:1054-1092`).
`CDarkMode::IsSupported()` only checks high contrast and visual styles
(`DarkMode.cpp:141-150`), and `IsEnabled()` only checks its own remapped colours
(`DarkMode.h:22-25`). So with the TDL switch off, the Windows dark setting has no effect
on TDL at all.

With TDL dark mode on, the caption and popup menus are dark; the menu bar strip stays
light:

- `GetSysColorOrBrush` explicitly leaves the menu colour indices unchanged:
  `COLOR_MENU`, `COLOR_MENUTEXT`, `COLOR_MENUHILIGHT`, `COLOR_MENUBAR`
  (`DarkMode.cpp:1170-1176`); menu icons render against `GetSysColor(COLOR_MENU)`
  (`Core/Shared/MenuIconMgr.cpp:287`).
- The theme hooks do not special-case menu classes: `MyGetThemeColor`,
  `MyDrawThemeBackground` and `MyDrawThemeText` only handle EDIT, DATETIMEPICK,
  COMBOBOX, TAB, BUTTON and explorer tree/list (`DarkMode.cpp:1664-1965`); TDL has no
  owner-draw menu (`TDCMainMenu` only builds items and calls `DrawMenuBar`).
- The non-client area is not painted by TDL itself: no `WM_NCPAINT`/`WM_NCACTIVATE`
  handling; the prototype applies the DWM dark-caption attribute instead. Caption colour
  indices are only listed under `#ifdef _DEBUG` to detect calls
  (`DarkMode.cpp:1228-1235`), not remapped.

### What Windows dark app mode would and would not affect

If TDL opted into Windows dark chrome while its own dark mode is on:

- **Affected (Windows/UxTheme-drawn):** title bar/frame (with the DWM attribute),
  popup menus and submenus (dark app-mode drawing), scrollbars, standard controls drawn
  through themes (buttons, checkboxes, radios, combos, edits, headers, list/tree views,
  tooltips, progress bars, month calendar, status bars), system dialogs (currently
  deliberately excluded by TDL's dark mode: `s_hwndCurrentExclusion`, `IsFileDialog`,
  `MySetWindowTheme`, `DarkMode.cpp:1610-1646`, `:1353-1382`), and the Preferences
  property-sheet list (already `Explorer`-themed, `PreferencesDlg.cpp:295`).
- **Classic menu bar strip is not themed:** the Windows app-mode opt-in does not theme
  the menu bar strip on Windows 11. Handling the undocumented
  `WM_UAHDRAWMENU`/`WM_UAHDRAWMENUITEM` messages to overdraw it was tried and rejected
  (see the prototype findings below) because it broke menu opening/behaviour. A real
  solution needs a proper custom menu bar control/owner-draw design, not overdrawing.
- **Not affected (TDL custom-drawn):** task tree/list rows, attribute bar, filter bar,
  custom toolbar, status bar, comments editor, home view, and the tasklist tab bar's
  text, close button, tag, per-tab colour bar, drag marker and background
  (`TabCtrlEx.cpp:435-535`, `:578-643`; background from the UI theme
  `m_theme.crAppBackDark` at `ToDoListWnd.cpp:1296`). Tab text and the close button are
  now contrast-aware (`GetBestTextColor(m_crBkgnd)`, see "Dark UI themes").
- **Tab bar is a hybrid:** `CTabCtrlEx`/`CXPTabCtrl` is a standard `CTabCtrl` whose tab
  backgrounds and pane are drawn through UxTheme `TAB` parts
  (`Core/3rdParty/XPTabCtrl.cpp:242-274`, `DrawThemesPart` at `:638-679`), while TDL
  paints text/close/tag/colours itself. Windows dark mode darkens the tab backgrounds
  and pane chrome; TDL dark mode overrides `TABP_PANE` with `DM_3DFACE`
  (`DarkMode.cpp:1812-1828`). TDL's tab text previously used the unremapped
  `COLOR_BTNTEXT`, which made Windows-dark tab backgrounds unreadable; it now uses
  `GetBestTextColor(m_crBkgnd)` (`TabCtrlEx.cpp:452-455`, `:529-532`, `:596`).
- **Hook conflicts to manage:** TDL's `GetSysColor`/`GetSysColorBrush` detours are
  process-wide and also serve comctl32/uxtheme internals, so Windows-drawn dark controls
  may receive TDL's `DM_*` greys instead of Windows' dark palette; and TDL's
  `MyDrawThemeBackground`/`MyGetThemeColor`/`MyDrawThemeText` overrides still repaint
  specific controls (EDIT background, combo border, date/time, tab pane, check/radio,
  explorer tree/list selection) with `DM_*` colours on top of Windows dark drawing.
- **Title bar vs menus:** `SetPreferredAppMode` does not darken the title bar (needs the
  DWM attribute per window); menus need the undocumented uxtheme ordinal 135 and are
  unavailable on older Windows 10 builds. `SetPreferredAppMode` must run before common
  controls create theme handles, which fits TDL's restart-only toggle (`ForceDark`
  gives dark chrome only when TDL dark mode is on regardless of the Windows setting;
  `AllowDark` follows Windows).
- **Theme handle mapping still works:** dark theme class names remain `TAB`, `EDIT`,
  `COMBOBOX`, etc., so `MyOpenThemeData`/`GetClass` (`DarkMode.cpp:1648-1662`) continue
  to match.

## Gaps and insights

1. **No discoverability.** The toggle prompt does not mention per-mode storage. The
   Theme and Colours page now has a hint at the top explaining that all colours and
   colour options are stored separately for Light and Dark Mode (fonts were split onto
   their own page by [UI-027](UI-027-preferences-fonts-and-theme-colours-pages.md));
   previously individual controls carried a `*` suffix.
2. **No indication of the active snapshot.** The dialog does not show that it is editing
   the dark or light colour set, or that the values will be stored under `DM_`/`LM_`.
3. **Silently disabled settings.** (Resolved for the UI theme by the dark-theme starter:
   theme selection is enabled in dark mode and defaults to `ThemeDark.xml`. Any remaining
   dark-mode disabled controls should still explain why.) The UI theme controls were
   previously disabled in dark mode without a reason
   (`PreferencesUIPage.cpp:199-208`; tooltip at `ToDoList.rc:4129` does not mention dark
   mode), so a user may think dark mode broke their theme.
4. **Colour settings are scattered.** Tasklist colours live on User Interface > Fonts
   and Colours, the UI theme is on User Interface > General, the dark mode switch is
   only in the Tools menu, and the dark chrome palette has no UI at all. There is no
   single place for colour-related configuration or for explaining scope.
5. **Base background and chrome palette are hard-coded.** `DM_WINDOW`/`DM_3DFACE` and
   the other `DM_*` values cannot be changed by the user; the UI theme is ignored in
   dark mode, so there is no alternative source for those colours.
6. **No Windows dark style integration.** Title bar and menus stay light even in TDL
   dark mode; with TDL dark mode off the Windows dark setting has no effect at all.
7. **First dark-mode run inherits light colours.** `Initialize` restores only when
   `[DarkMode\Colors]` already exists (`TDCDarkMode.cpp:125`), so the first dark session
   shows the user's light colours until they change them, and those inherited values
   become the dark snapshot on exit. Dark defaults in `COLORPREFS` are only used for
   missing keys in an existing snapshot.
8. **Snapshot saved only on clean exit.** `SaveColors` runs from `OnNcDestroy`; a crash
   or forced termination loses colour edits made in that session.
9. **Restart-only toggle.** Per-mode settings cannot be previewed in the other mode
   without a restart.
10. **INI coupling.** External INI edits and preference import/export only affect the
    active mode's keys unless the `DM_`/`LM_`-prefixed entries in `[DarkMode\Colors]`
    are also edited.

## Proposed improvements

### 1. Dedicated **Colour Theme** Preferences page (target architecture)

Add one page under `User Interface` (e.g. **Colour Theme**) that owns everything
colour-related and explains it in place:

- **Mode:** TDL dark mode switch (moved from Tools or mirrored there), with the existing
  restart prompt; optionally a future `Follow Windows` choice. A short note that the
  setting applies on restart.
- **Scope / parts affected:** explicit toggles for which parts of the app dark mode (and
  Windows dark chrome) affects, for example:
  - Windows title bar and menus (Windows dark chrome opt-in, see step 3);
  - standard controls and system dialogs;
  - tasklist tree/list colours (existing per-mode colour set);
  - text editor / comments;
  - tasklist tab bar;
  - custom toolbars and status bar.
  Persist each as a preference and honour it in the paint/opt-in paths.
- **App palette:** editable dark palette values — base window background
  (`DM_WINDOW`), panel/chrome background (`DM_3DFACE`), text, highlight, disabled text,
  menu/title-bar colours — with defaults matching today's constants and a
  **Reset to defaults** button (see step 4).
- **Tasklist colours:** the colour section on Theme and Colours (fonts are now on the
  separate Fonts page from [UI-027](UI-027-preferences-fonts-and-theme-colours-pages.md))
  keeps the existing per-mode storage or the simplified model from step 5. Includes
  priority and attribute colour schemes, gridlines, done/due/start colours, alternate
  lines, flagged, reference, group header background and `ColorTaskBackground`.
- **UI theme:** theme selection (`UseUITheme`/`UIThemeFile`) moves here with an explicit
  note that themes apply to TDL-drawn chrome and can be selected per mode
  (`ThemeDark.xml` is the default for dark mode); standard controls and dialogs still
  follow the `DM_*`/system palette. This replaces the earlier silent disabling in dark
  mode.
- **Quick reminders / help text:** a compact info area on the page explaining:
  - which settings are stored separately per mode and which are shared;
  - which settings have no effect in dark mode;
  - which settings require a restart;
  - what each scope toggle affects (e.g. "Windows title bar and menus are drawn by
    Windows; custom tasklist and editor colours always come from the settings above").
  Reuse the tooltip infrastructure from [UI-010](UI-010-preferences-tooltips.md); the
  page grouping should align with [UI-015](UI-015-preferences-reorganization.md) and
  the section highlighting from [UI-014](UI-014-preferences-section-highlight.md).

### 2. Minimum interim: mark per-mode and dark-ignored settings in the existing dialog

Do this first, without moving pages or changing keys:

- **Implemented (2027-01-01):** on **User Interface > Theme and Colours** (formerly Fonts
  and Colours),
  `CPreferencesUITasklistColorsPage::OnInitDialog` appends `*` at runtime to the labels
  of the per-mode controls (priority colouring/options/HLS, gridlines, alternate line,
  group header background, task background colour, the four task-title colouring
  options, and the started/starts-today/due/due-today/completed/flagged/reference task
  colour checkboxes). The suffix is appended after dialog localisation so existing
  translations are preserved. The page now shows a single hint at the top
  (`All colours and colour options below are stored separately for Light and Dark Mode.`
  in `IDD_PREFUITASKLISTCOLORS_PAGE`) instead of the earlier per-control `*` suffix.
- Still open: mark the dark-ignored theme controls with a reason, optionally show the
  active mode in the dialog/page, and mention per-mode colours in the toggle prompt.

- Add a page-level note or info text on **User Interface > Theme and Colours** stating
  that colours and colour options are stored separately for light and dark mode, while
  fonts and the "use tree font" options are shared on the **Fonts** page.
- Mark the per-mode controls (for example a `(per mode)` suffix or an info icon with a
  tooltip) for the keys in the table above.
- Give the dark-ignored theme controls a reason: keep `UseUITheme`/`UIThemeFile`
  disabled in dark mode, but change their tooltip/text to say "UI themes apply to light
  mode only; dark mode uses its own palette" (`PreferencesUIPage.cpp:199-208`,
  `ToDoList.rc:4129`). Ensure the tooltip works for disabled controls or add a short
  explanatory label beside them.
- Optionally show the active mode in the Preferences dialog title or on the Fonts and
  Colours page so the user knows which snapshot is being edited.
- Mention per-mode tasklist colours in the **Tools > Toggle Dark Mode** prompt
  (`ToDoList.rc:5135-5136`).

Acceptance: with dark mode on, the user can see which settings are mode-specific and
why the disabled theme controls are disabled.

### 3. Windows dark chrome only when TDL dark mode is on

Integrate the Windows dark app style so the app looks homogeneous in dark mode, while
leaving light mode untouched:

- In `CTDCDarkMode::Initialize` (startup, before any window/control is created) call the
  uxtheme app-mode function (ordinal 135) with `ForceDark` when TDL dark mode is on, so
  the Windows chrome follows TDL's switch rather than the Windows light/dark setting.
  Fall back gracefully on builds where it is unavailable; if a `Follow Windows` mode is
  added later, use `AllowDark` instead.
- Darken the title bar of the main window and top-level dialogs with
  `DwmSetWindowAttribute(DWMWA_USE_IMMERSIVE_DARK_MODE, TRUE)` when dark mode is on
  (the uxtheme opt-in does not change the caption). Revisit on `WM_SETTINGCHANGE` if
  following Windows.
- Let Windows draw the menu bar and popup menus with the dark app mode where supported;
  fall back to owner-draw only if required for older Windows 10 builds. Call the opt-in
  early enough that existing menus are included (and flush menu themes if needed).
- Decide a single palette owner before enabling both mechanisms:
  - recommended: align `DM_WINDOW`/`DM_3DFACE`/text defaults with the Windows dark
    palette (or make the Windows dark palette the default for the editable palette in
    step 4) so Windows-drawn and TDL-drawn surfaces match;
  - audit the process-wide `GetSysColor` hooks so Windows-drawn controls are not fed
    TDL greys, and trim/guard `MyDrawThemeBackground`/`MyGetThemeColor`/
    `MyDrawThemeText` overrides that would repaint over Windows-dark theme parts;
  - fix custom-drawn controls that assume system colours: tab text
    (`TabCtrlEx.cpp:594`, close button `:530`), tags, per-tab colours, drag marker, and
    any other TDL-drawn text on a Windows-dark background.
- Revisit the file-dialog exclusions (`s_hwndCurrentExclusion`) if system dialogs should
  also become dark; otherwise keep them excluded deliberately.
- Honour the scope toggles from the Colour Theme page (e.g. a user can disable Windows
  chrome and keep only TDL's client-area dark mode).

#### Prototype findings (2027-01-01)

A first prototype in `Core/Shared/DarkMode.cpp` now calls the uxtheme app-mode opt-in
(`SetPreferredAppMode(ForceDark)` plus `FlushMenuThemes`) when `CDarkMode::Enable(TRUE)`
runs, allows dark mode for top-level windows (`AllowDarkModeForWindow`) and applies
`DWMWA_USE_IMMERSIVE_DARK_MODE` (20, falling back to 19) to top-level windows on
`WM_NCCREATE`/`WM_CREATE`/`WM_INITDIALOG`/`WM_SHOWWINDOW` and via `EnumWindows` in
`Enable`. Observed in a Debug build with dark mode on (temp INI/tasklist):

- **Darkened:** main window and dialog title bars (black caption with white text), popup
  menus and submenus (Windows dark menu drawing), and the existing TDL dark
  tasklist/client area and dialog controls.
- **Menu bar strip stays light:** the classic menu bar strip is not themed by the
  Windows app-mode opt-in on this Windows 11 build. Overdrawing it by handling
  `WM_UAHDRAWMENU`/`WM_UAHDRAWMENUITEM` was tried and rejected (below).
- **Not affected by Windows chrome:** the custom-drawn toolbar, filter bar and tasklist
  tab bar stay light because they are TDL-drawn surfaces using UI-theme colours
  (`m_theme`), not Windows theme parts. They belong to the TDL palette/scope work
  (steps 1 and 4) and need explicit dark colours.
- The process-wide `GetSysColor` hooks did not visibly break the dark title bar or
  dialog controls in this quick pass, but a full audit (tab text, custom controls,
  system dialogs) is still required before shipping.

#### Rejected: overdrawing the menu bar via `WM_UAHDRAWMENU` (2027-01-01)

Tried handling the undocumented `WM_UAHDRAWMENU`/`WM_UAHDRAWMENUITEM` messages in
`WindowProcEx` to paint the menu bar strip dark (fill `MENUBARINFO.rcBar` and draw item
text/highlight). Findings, kept for future reference:

- The HDC provided with `WM_UAHDRAWMENU` uses **screen coordinates**; offsetting
  `rcBar`/`GetMenuItemRect` by the window origin shifted the drawn bar by the window
  border (~12 px), leaving the native light menu bar visible around it.
- Drawing during window creation/hidden state caused the main frame to stay hidden while
  a painted menu bar appeared on screen ("only menu bar visible, no app"); restricting
  drawing to `IsWindowVisible(hWnd)` avoided that symptom.
- Even with coordinates and visibility fixed, overdrawing the menu bar introduced
  behavioural problems: the menu did not open properly and other menu interactions
  broke. The approach was reverted; `DM_MENU`/`DM_MENUHILIGHT` and the `COLOR_MENU`
  remaps were removed too (they did not darken the strip and were unnecessary once the
  overdraw was removed).
- Do not re-attempt by overdrawing the system menu bar. Darkening the strip would
  require a proper custom menu bar control or a complete owner-draw design that keeps
  all menu interaction/accelerators/hover/disabled/check states working.

### 4. Configurable base background and chrome palette

Make the hard-coded `DM_*` palette runtime-configurable:

- Replace the `DM_*` constants with a small runtime palette struct initialised in
  `CDarkMode::Enable()` from an INI section (e.g. `[DarkMode\Palette]`), defaulting to
  today's values (`DM_WINDOW = RGB(63,64,65)`, `DM_3DFACE = RGB(119,120,121)`, text,
  highlight, hotlight, disabled text).
- Define derivation rules for dependent colours (`DM_HIGHLIGHTTEXT = DM_WINDOWTEXT`,
  `DM_DISABLEDSTATICTEXT`/`DM_DISABLEDEDITTEXT` as percentages of `DM_WINDOWTEXT`,
  `DM_HOTLIGHT`) or expose them separately.
- Move dark-mode detection from the colour comparison in `IsEnabled()`
  (`DarkMode.h:22-25`) to an explicit flag so custom `DM_WINDOW`/`DM_3DFACE` values do
  not break it.
- Replace direct constant uses with accessors (`DarkMode.cpp:1257-1948`,
  `TDCDarkMode.cpp:77-78`, `HILITE_SECTION_BACKCOLOUR_DARK` in `PreferencesDlg.cpp:42-46`,
  and the literals in `GanttStruct.cpp:83` / `RulerRichEditCtrl.cpp:1159-1189`).
- Preload the palette into globals before attaching the Detours hooks (the hooks are
  called continuously) and invalidate cached brushes in `GetColorOrBrush` (see the
  comment at `DarkMode.cpp:1322`).
- Make `MyGetThemeColor`/`MyDrawThemeBackground` consume the runtime palette as well.
- Expose the palette on the Colour Theme page (step 1) with reset-to-defaults and a
  contrast warning for combinations that would make disabled text or highlight text
  unreadable. Light mode uses the system colours, so this palette needs no light/dark
  snapshot swap.

### 5. Snapshot persistence and first-run defaults

- Persist the per-mode snapshot when preferences are accepted/applied and whenever
  `CPreferences::Save()` runs from the normal paths, so a crash does not lose colour
  edits; keep `Release()` as an idempotent final safety net.
- Seed the `DM_DEFAULT` values on the first dark-mode run instead of inheriting the
  light values (`TDCDarkMode.cpp:125`), while leaving existing snapshots untouched.
  Implemented in the dark-theme starter: `TDCDarkMode.cpp:146-170` snapshots the current
  light values as `LM_*` first, then restores the `DM_*` defaults.
- If the Colour Theme page writes per-mode keys directly, the copy-on-exit swap can be
  replaced by direct storage; otherwise keep the swap but make it explicit in the INI
  documentation.

### 6. Dark UI themes and Detours (implemented starter, 2027-01-02)

A dark UI theme starter is now implemented without changing the `DM_*` constants or the
Detours hooks:

- `ThemeDark.xml` was added to the resources repository under `Themes/` and copied into
  the build resource folders. It reproduces the chrome colours the program currently
  derives from `DM_3DFACE`/`DM_WINDOW`/`DM_WINDOWTEXT` and the hooked `GetSysColor`
  fallbacks, so selecting it preserves today's dark chrome appearance.
- `CPreferencesUITasklistColorsPage::GetUITheme()` and `OnFirstShow()` no longer exclude
  dark mode (`Core/ToDoList/PreferencesUITasklistColorsPage.cpp:271`, `:449-456`).
- `UseUITheme` and `UIThemeFile` are swapped per mode in `CTDCDarkMode`
  (`Core/ToDoList/TDCDarkMode.cpp:44-117`, `:259-268`): light defaults to
  `ThemeBlue.xml`, dark to `ThemeDark.xml`. The page default also follows
  `CDarkMode::IsEnabled()` (`PreferencesUITasklistColorsPage.cpp:902-905`).
- The first dark session snapshots the current light values as `LM_*` in
  `[DarkMode\Colors]` and then restores `DM_*` defaults
  (`Core/ToDoList/TDCDarkMode.cpp:146-170`), so dark mode gets its own defaults and the
  light snapshot is not lost.
- `CUIThemeFile::LoadThemeFile` derives missing `APPTEXT`/`STATUSBARTEXT` from the
  background luminance instead of leaving the dark-hooked system colour
  (`Core/Interfaces/UIThemeFile.cpp:150-161`), keeping light themes readable when
  selected in dark mode and vice versa.
- Custom-drawn chrome text no longer relies on the unremapped `COLOR_BTNTEXT`: tab text,
  selected-tab custom-colour text and the close button use
  `GraphicsMisc::GetBestTextColor(m_crBkgnd)` (`Core/Shared/TabCtrlEx.cpp:452-455`,
  `:529-532`, `:596`), and column-header context text uses `COLOR_WINDOWTEXT`
  (`Core/ToDoList/TDLTaskCtrlBase.cpp:4216`).
- The page hint now states that themes are also stored separately for Light and Dark
  Mode (`Core/ToDoList/ToDoList.rc:614`).

#### Why the theme was disabled and how Detours constrains it

- The old guard (`!CDarkMode::IsEnabled()`) existed because the bundled themes are light
  palettes: loading one in dark mode would paint TDL-drawn chrome light while the
  tasklist and standard controls stayed dark via `DM_*`, and tab text used the
  unremapped `COLOR_BTNTEXT`. There was also no per-mode theme key. With per-mode
  selection, contrast-derived text fallbacks and the tab/header fixes, the guard is no
  longer needed.
- A theme XML adds no Detours hooks. `CUIThemeFile` is plain data consumed by TDL's own
  painting; Detours only hooks system/UxTheme APIs (`GetSysColor`, `GetSysColorBrush`,
  `CallWindowProc`, `DefWindowProc`, UxTheme exports) for standard controls. No new
  patchability, export-forwarding or thread-update concerns arise.
- **Hook ordering:** `CDarkMode::Enable()` attaches the hooks in `InitDarkMode`
  (`Core/ToDoList/ToDoList.cpp:1506` → `Core/ToDoList/TDCDarkMode.cpp:132`) before the
  main window exists; `InitUITheme()` runs later
  (`Core/ToDoList/ToDoListWnd.cpp:455`, `:1078-1092`). `CUIThemeFile::LoadThemeFile()`
  calls `Reset()` (`Core/Interfaces/UIThemeFile.cpp:128-172`, `:198-218`), which reads
  the hooked `GetSysColor`, so colours omitted from the XML fall back to `DM_*` values.
  `APPTEXT`/`STATUSBARTEXT` override that fallback with a contrast-derived colour; other
  keys should still be defined explicitly in a dark theme XML.
- **Scope split:** the theme XML only drives TDL-drawn chrome (toolbars, status bar, tab
  bar, filter bar, splitters, home/extension windows). Standard controls, dialogs and
  menus still get the process-wide `GetSysColor`/UxTheme remaps, which use fixed `DM_*`
  constants (`Core/Shared/DarkMode.h:12-13`, `Core/Shared/DarkMode.cpp:37-43`,
  `:1231-1318`). A theme with values equal to today's `DM_*` stays consistent; a much
  darker theme makes TDL chrome darker than the standard controls.
- **Making standard controls follow the theme:** this is where the hook architecture
  constrains it. `DM_*` are compile-time constants, `CDarkMode::IsEnabled()` detects dark
  mode by comparing `GetSysColor` against those exact values
  (`Core/Shared/DarkMode.h:22-25`), and brushes are cached in `s_mapBrushes`
  (`Core/Shared/DarkMode.cpp:481-498`). A runtime palette loaded before `Enable`, an
  explicit enabled flag instead of colour comparison, and brush-cache invalidation are
  required — the work described in step 4. Using the current static values for the
  starter theme avoids all of that.
- **UxTheme hooks and Windows dark mode:** `MyGetThemeColor`/`MyDrawThemeBackground`/
  `MyDrawThemeText` repaint specific control parts with `DM_*` over themed drawing, and
  `SetWindowsDarkAppMode(TRUE)` is called at `Core/Shared/DarkMode.cpp:229`. Those still
  apply regardless of the theme XML, so a theme that diverges from `DM_*` needs the hook
  audit mentioned in step 3.
- **Detours mechanics:** inline hooks are x86-only, matching the Win32-only project, and
  are already attached to resolved exports (`Core/Shared/DarkMode.cpp:234-268`). The
  uxtheme ordinals 133/135/136 are called directly, not through Detours. When
  `IsSupported()` is false (high contrast/no visual styles), dark mode and the hooks are
  inactive anyway.

#### Starter files and tests

- `ToDoList_Resources/Themes/ThemeDark.xml` (sibling resources repository, source of
  truth; copied to `Core/ToDoList/Unicode_Debug/Resources/Themes` and
  `Core/ToDoList/unicode_release/Resources/Themes`).
- `Core/ToDoList/TDCDarkMode.cpp`, `Core/ToDoList/PreferencesUITasklistColorsPage.cpp`,
  `Core/Interfaces/UIThemeFile.cpp`, `Core/Shared/TabCtrlEx.cpp`,
  `Core/ToDoList/TDLTaskCtrlBase.cpp`, `Core/ToDoList/ToDoList.rc`.
- `CPreferencesTest::UIThemeFile` covers contrast-derived `APPTEXT`/`STATUSBARTEXT`
  fallbacks and explicit theme text colours.

## Upstream starting point

The upstream code has no per-mode preference split, no dark-mode settings UI and no
Windows dark app-mode integration; the current behaviour is upstream
`DarkMode.cpp`/`DarkMode.h` plus the fork-added `CTDCDarkMode` snapshot logic
(`TDCDarkMode.cpp`) and the Preferences dark-mode conditionals
(`PreferencesUIPage.cpp:199-208`, `:365-372`; `PreferencesDlg.cpp:42-46`; the UI-theme
condition was later removed from `PreferencesUITasklistColorsPage.cpp`). Steps 2 and 5
are fork-local; step 3 adds a contained startup opt-in and caption/menu handling; step 4
would need a runtime-palette adapter so `Core/Shared/DarkMode.*` changes stay
re-applicable after upstream merges.

## Files likely touched

- `Core/ToDoList/ToDoList.rc`, `Core/ToDoList/resource.h` — new Colour Theme page
  template, tooltips, note strings, toggle prompt.
- `Core/ToDoList/PreferencesDlg.cpp/.h` — register the new page; move colour/theme
  settings from the UI page.
- `Core/ToDoList/PreferencesUITasklistColorsPage.cpp/.h` — split colours from fonts or
  relocate colour controls.
- `Core/ToDoList/PreferencesUIPage.cpp/.h` — move `UseUITheme`/`UIThemeFile`, dark-mode
  explanation for theme controls.
- `Core/ToDoList/TDCDarkMode.cpp/.h` — palette load, first-run defaults, save timing,
  Windows app-mode opt-in, scope toggles.
- `Core/Shared/DarkMode.cpp/.h` — runtime palette, caption/menu/tab handling, opt-in
  helpers.
- `Core/Shared/TabCtrlEx.cpp` — dark-aware tab text/close/tag colours.
- `Core/ToDoList/ToDoListWnd.cpp`, `Core/ToDoList/TDLTaskCtrlBase.cpp`,
  `Core/ToDoList/TDLSimpleTextContentCtrl.cpp` — consume palette/scope settings.
- `docs/APPLICATION_STATE.md` — new preference sections and save timing.

## Settings

No new keys are required for step 2 or the dark-theme starter. Steps 1, 3 and 4 would
add keys, for example:

- `[DarkMode\Palette]` — base window background, panel/chrome background, text,
  highlight, hotlight, disabled text (or `DM_*` names);
- `[Preferences]` — dark-mode scope toggles (Windows chrome, system dialogs, tab bar,
  editor, custom toolbars/status bar) and optional `Follow Windows` mode;
- `[Preferences]` — `UseUITheme`/`UIThemeFile` move under the Colour Theme page but keep
  their existing key names. The dark-theme starter now stores them per mode in
  `[DarkMode\Colors]` as `DM_UseUITheme`/`DM_UIThemeFile` and `LM_UseUITheme`/
  `LM_UIThemeFile` (defaults: light `TRUE`/`ThemeBlue.xml`, dark `TRUE`/`ThemeDark.xml`).

Any new keys must not collide with the existing `DM_`/`LM_` snapshot prefixes and must
be documented here and in `docs/APPLICATION_STATE.md`.

## Risks

- A configurable palette and Windows dark chrome can produce mixed palettes or
  unreadable combinations (disabled text vs window, highlight vs highlight text, tab
  text on Windows-dark tab backgrounds); require defaults, warnings and explicit scope
  toggles.
- The uxtheme app-mode API is undocumented and version-dependent; older Windows 10
  builds have no dark menus, and behaviour can change across Windows updates. Keep a
  graceful fallback and test on supported OS versions.
- Process-wide `GetSysColor` Detours affect Windows-drawn controls too; changing the
  opt-in without auditing the hooks can double-paint or corrupt standard control
  colours.
- Moving colour/theme controls between Preferences pages must preserve existing keys
  and defaults; resource changes require deleting `Core/ToDoList/Unicode_Debug/ToDoList.res`
  before an incremental build (see `AGENTS.md`).
- Changing the first-run behaviour (step 5) must not affect users with an existing
  `[DarkMode\Colors]` section. The starter snapshots the light values as `LM_*` before
  seeding dark defaults, so light customisations are preserved.
- A dark theme XML that omits keys falls back to the hooked `GetSysColor`/`DM_*` values
  (and contrast-derived `APPTEXT`/`STATUSBARTEXT`); define all keys explicitly for
  deterministic colours.
- A theme diverging from `DM_*` only recolours TDL-drawn chrome; standard controls and
  dialogs remain on the `DM_*` palette until step 4.
- Moving the snapshot save earlier must not write `DM_`/`LM_` copies while the other
  mode is active or overwrite the inactive snapshot.

## Test notes

- Manual: in dark mode open Preferences > User Interface > Theme and Colours and verify
  the theme checkbox/combo are enabled, `Dark` is listed and selected by default, and
  changing the theme in dark mode does not change the light-mode selection; verify the
  tab bar text, close button and per-tab colours remain legible. In the new Colour Theme
  page verify mode switch, scope toggles, palette edit/reset, theme selection and reminder
  text.
- Windows chrome: with TDL dark mode on, verify title bar, menu bar/popups, scrollbars
  and standard dialogs are dark (and that they stay light when TDL dark mode is off
  even if Windows is dark); check the tab bar text/close/tag/per-tab colours remain
  legible; check light mode is unchanged.
- Palette: change the base background/panel colours and verify task tree, text editor,
  controls, dialogs and tab bar all follow the same palette; check disabled/highlight
  text contrast.
- INI: confirm `[DarkMode\Colors]` holds `DM_*` values after a dark session and `LM_*`
  after a light session, and that the normal keys match the active mode after startup.
- Existing automated tests (`Core\TDLTest\Unicode_Debug\TDLTest.exe`) should remain
  green (verified 2027-01-02: 310514/310514 passed, including
  `CPreferencesTest::UIThemeFile`); add unit coverage for palette loading/derivation,
  first-run default seeding and scope-toggle parsing if implemented.
