# UI-026: User-configurable tasklist and comments editor colours

Status: **Done** (implemented, built and covered by `TDLTest`; interactive check pending)

## Goal

Make the remaining colours that are neither covered by the UI theme nor by the existing
per-mode tasklist colour settings user-changeable, with the same separate light/dark
storage as the existing changeable colours.

## Colour audit

The application's colours fall into three groups:

1. **Already user-changeable per mode** (see `UI-024`): task title colouring (task
   background, priority, assigned colours), gridlines, alternate rows, group header
   background, started/start-today/due/due-today/done/flagged/reference colours,
   priority low/high and individual priority/attribute colours.
2. **Controlled by the UI theme** (`CUIThemeFile` / `UITHEME`): application background,
   toolbar/status/filter bar, tasklist tab bar, task attribute bar and other chrome.
   These are intentionally not duplicated as individual preferences. In dark mode the UI
   theme is disabled (`CPreferencesUIPage::GetUITheme()` returns empty), so these surfaces
   fall back to system/dark palette colours; making the whole chrome themable in dark
   mode remains the scope of `UI-024`.
3. **Hard-coded or system-only colours that could not be changed at all**:
   - tasklist view background (`GetSysColor(COLOR_WINDOW)`);
   - tasklist default title/column text (`GetSysColor(COLOR_WINDOWTEXT)`);
   - trailing task comments in the tasklist (`RGB(98,98,98)` / `RGB(164,164,164)` chosen
     from row luminance);
   - comments editor background (system window colour when editable, `COLOR_3DFACE` when
     read-only, in both `TDLSimpleTextContentCtrl` and the RTF control);
   - comments editor default text colour;
   - Markdown preview background/text (derived from the system window colours).

The five missing items in group 3 are now configurable. Other remaining hard-coded
candidates were deliberately left out for now:

- whitespace display markers in the comments editor (`RGB(140,140,140)`);
- selection highlight colours (system/dark palette);
- tasklist column-header context text (`COLOR_BTNTEXT`);
- Home view file text colours and Find-task expression AND/OR colour;
- info-tip border/grey text;
- optional extension views (Gantt, Calendar, Kanban, Workload, Burndown), which have
  their own colour settings/themes.

## What changed

New settings on **Preferences > User Interface > Theme and Colours**, in a new
**Tasklist & Comments Colours** group. Each has a checkbox to opt in (unchecked means
the existing system/dark default) and a colour button:

| Preference | Boolean key in `[Preferences]` | Colour key in `[Preferences\Colors]` | Default when enabled |
|---|---|---|---|
| Tasklist background | `SpecifyTasklistBackgroundColor` | `TasklistBackground` | Light `RGB(255,255,255)`, Dark `DM_WINDOW` |
| Tasklist text | `SpecifyTasklistTextColor` | `TasklistText` | Light `RGB(0,0,0)`, Dark `RGB(253,254,255)` |
| Tasklist comments | `SpecifyTasklistCommentsColor` | `TasklistComments` | Light `RGB(98,98,98)`, Dark `RGB(164,164,164)` |
| Comments editor background | `SpecifyCommentsBackgroundColor` | `CommentsBackground` | Light `RGB(255,255,255)`, Dark `DM_WINDOW` |
| Comments editor text | `SpecifyCommentsTextColor` | `CommentsText` | Light `RGB(0,0,0)`, Dark `RGB(253,254,255)` |

All five boolean keys were added to `NUMERICPREFS` and all five colour keys to
`COLORPREFS` in `Core/ToDoList/TDCDarkMode.cpp`, so they are stored separately for light
and dark mode; the page shows a single hint at the top explaining that all colours and
colour options are stored separately for light and dark mode.

Files:

- `Core/ToDoList/PreferencesUITasklistColorsPage.h/.cpp`
- `Core/ToDoList/PreferencesDlg.h`
- `Core/ToDoList/TDCToDoCtrlPreferenceHelper.cpp`
- `Core/ToDoList/ToDoCtrl.h`, `Core/ToDoList/TabbedToDoCtrl.h/.cpp`
- `Core/ToDoList/TDLTaskCtrlBase.h/.cpp`,
  `Core/ToDoList/TDLTaskTreeCtrl.h/.cpp`, `Core/ToDoList/TDLTaskListCtrl.h/.cpp`
- `Core/ToDoList/TDLSimpleTextContentCtrl.h/.cpp`
- `Core/ToDoList/TDLMarkdownPreviewCtrl.h/.cpp`
- `Core/RTFContentCtrl/RulerRichEditCtrl.h/.cpp`,
  `Core/RTFContentCtrl/RTFContentControl.cpp`
- `Core/ToDoList/ToDoList.rc`, `Core/ToDoList/resource.h`
- `Core/ToDoList/TDCDarkMode.cpp`
- `Core/TDLTest/PreferencesTest.cpp/.h`

Implementation details:

- `CTDLTaskCtrlBase` stores the three tasklist colours and exposes
  `GetTaskListBackgroundColor()` / `GetTaskListTextColor()` plus a configurable trailing
  comments colour. If a custom tasklist background is set but no text colour is specified,
  the default text colour is chosen for contrast with that background. The tasklist
  background/text are applied to the tree control, list view and attribute-column list
  via `ApplyTaskListColors()` (overridden by the tree/list views); custom-drawn rows,
  selection backgrounds, the empty control area and the reminder-date placeholder use the
  same helpers.
- `CTDLSimpleTextContentCtrl` stores the comments editor background/text colours. They are
  applied to the RichEdit background and to the default/all-text character format;
  `SetReadOnly()` re-applies them, and if only a custom background is set the text colour
  is chosen for contrast. `CTDLMarkdownPreviewCtrl` uses the same custom colours for its
  CSS so the Markdown preview matches the editor.
- The RTF content control reads the comments background preference in
  `LoadPreferences()` (including app-only updates) and applies it in
  `CRulerRichEditCtrl::SetReadOnly()`; rich-text foreground formatting is left to the
  document itself.
- Tasklist colour changes are propagated to open tasklists through
  `CTDCToDoCtrlPreferenceHelper` and synchronised between the tree and flat list views by
  `CTabbedToDoCtrl`.

## Risks

- A custom tasklist background with task-specific title colours (due, priority, etc.) can
  still produce low contrast; those per-task colours keep their existing precedence.
- The comments editor text colour is applied through `EM_SETCHARFORMAT` for all text;
  change notifications are suppressed during the update, but the operation briefly
  touches the rich-edit formatting state.
- The RTF control applies the custom background but not a custom foreground colour, to
  avoid overwriting rich-text character formatting.

## Tests

- `CPreferencesTest::TasklistAndCommentsColors`: verifies defaults (`CLR_NONE`), loading
  enabled colours from `[Preferences\Colors]`, and that unchecked settings ignore stored
  colours.
