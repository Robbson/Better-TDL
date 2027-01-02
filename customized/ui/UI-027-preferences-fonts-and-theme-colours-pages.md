# UI-027: Split Fonts and Colours into Fonts and Theme and Colours pages

Status: **Done** (implemented, built and covered by `TDLTest`; interactive check pending)

## Goal

Separate font settings from colour and theme settings, and order the colour page from
general to specific:

1. **User Interface > Fonts** – tasklist, comments, reminders and find-results fonts.
2. **User Interface > Theme and Colours** – theme selection and all colour settings,
   arranged as:
   - Theme Selection
   - Tasklist & Comments Colours (including Show gridlines, Alternate line colour and
     Group header background colour)
   - Task Colouring
   - Attribute Colors (with Colour Priority Column)

The theme selector previously on **User Interface > General** moves to the top of the
new **Theme and Colours** page.

No preference keys, defaults or persisted values change.

## What changed

### New Fonts page

- Added `Core/ToDoList/PreferencesUIFontsPage.h/.cpp` (`CPreferencesUIFontsPage`,
  `IDD_PREFUIFONTS_PAGE`).
- Moved the font controls, DDX, tooltips, search text, enable/disable logic, font getters
  and `IncrementTreeFontSize`/`RestoreTreeFontSize` helpers from
  `CPreferencesUITasklistColorsPage` into the new page.
- Moved the `IDC_TREEFONTSIZE` and `IDC_COMMENTSFONTSIZE` `DLGINIT` entries to the new
  dialog template.
- `CPreferencesDlg` now delegates font getters and comments-font change notifications to
  `m_pageUIFonts`.

### Theme and Colours page

- Reused `CPreferencesUITasklistColorsPage` (`IDD_PREFUITASKLISTCOLORS_PAGE`) as the
  Theme and Colours page.
- Moved the theme selector (`IDC_USEUITHEME`, `IDC_UITHEMEFILE`), its DDX, tooltip,
  enable/disable logic, search text, `UseUITheme`/`UIThemeFile` load/save, `OnUseuitheme`
  and `GetUITheme()` from `CPreferencesUIPage` to the colour page.
- Reorganised the dialog layout into the four requested sections:
  1. `IDC_THEMESELECTIONGROUP`: theme checkbox and theme combo.
  2. `IDC_TASKLISTCOLORSGROUP`: gridlines, alternate line, group header background,
     tasklist background/text/comments and comments editor background/text.
  3. `IDC_TASKCOLOURGROUP`: task-background colouring, title-colouring mode with its
     attribute selector/value-colour controls, and the status colours.
  4. `IDC_ATTRIBUTECOLORSGROUP`: the **Colour 'Priority' column** controls.
- Removed the per-control `*` suffix logic. A single hint at the top of the page states
  that all colours and colour options on the page are stored separately for Light and
  Dark Mode.

### Index / navigation

- `CPreferencesDlg` page enum now has `PREFPAGE_UIFONTS` followed by
  `PREFPAGE_UITHEMECOLOR`.
- New index path string `IDS_PREF_UIFONTS` (`User Interface>Fonts`) and
  `IDS_PREF_UITASKCOLOR` now resolves to `User Interface>Theme and Colours`.
- Page order in the tree: `User Interface > Fonts` then
  `User Interface > Theme and Colours`.

### Files

- `Core/ToDoList/PreferencesUIFontsPage.h/.cpp` (new)
- `Core/ToDoList/PreferencesUITasklistColorsPage.h/.cpp`
- `Core/ToDoList/PreferencesUIPage.h/.cpp`
- `Core/ToDoList/PreferencesDlg.h/.cpp`
- `Core/ToDoList/ToDoList.rc`, `Core/ToDoList/resource.h`
- `Core/ToDoListLib/ToDoListLib.vcxproj`, `.vcxproj.filters`
- `Core/TDLTest/PreferencesTest.cpp/.h`

## Risks

- The old **Fonts and Colours** page no longer exists; links/help text referring to that
  page name should use **Fonts** or **Theme and Colours** instead.
- Search index paths change for both pages, so saved search terms still match their
  settings but the tree shows the new page names.
- The Theme and Colours dialog is shorter than the previous combined page; all controls
  were repositioned and verified against the dialog template.

## Tests

- `CPreferencesTest::FontPreferences`: default font values, tree font load and
  `CommentsUseTreeFont` behaviour on the new Fonts page.
- `CPreferencesTest::TasklistAndCommentsColors`: unchanged colour preference loading.
- `CPreferencesSearchIndex::DialogTemplates`: checks the new fonts template (`341`) and
  the Theme and Colours template (`157`).
