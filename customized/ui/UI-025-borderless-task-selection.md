# UI-025 — Borderless tasklist selection band

## Goal

Match the old (6.8.10) tasklist selection look more closely by removing the 1 px
outline around the selected task row. The current custom-drawn tasklist uses the
Windows `Explorer::ListView` `LIS_MORESELECTED` theme state, which paints a light blue
fill with a dark outline. The outline's bottom edge overlaps the horizontal gridline
below the selected task.

Because the other views and plugins still use the standard bordered selection, the
borderless style is opt-in via a new legacy preference rather than the default.

## Upstream starting point

`CTDLTaskCtrlBase::OnListCustomDraw` and `CTDLTaskCtrlBase::OnPostPaintTaskTitle`
(`Core/ToDoList/TDLTaskCtrlBase.cpp`) draw selection with
`GraphicsMisc::DrawExplorerItemSelection`. On themed Windows the helper paints the
`LIS_MORESELECTED` theme state twice for focused selection and once for unfocused
selection. In classic/unthemed mode the `GMIB_THEMECLASSIC` path draws a bordered
rectangle via `GraphicsMisc::DrawRect`.

## Implementation

- Added `GMIB_NOBORDER` to the `DrawExplorerItemSelection` flags
  (`Core/Shared/GraphicsMisc.h`).
- When `GMIB_NOBORDER` is set, `DrawExplorerItemSelection` fills the selection rect
  with `GetExplorerItemSelectionBackColor` and skips the themed border. The classic
  `GMIB_THEMECLASSIC` path also suppresses its border (`GMDR_NONE`).
- Added **User Interface > Legacy > Use legacy borderless selection (v6.8 style)**,
  default off, persisted as `LegacyBorderlessSelection=0|1` in `[Preferences]`.
- Both tasklist selection call sites (`OnListCustomDraw` and `OnPostPaintTaskTitle`)
  add `GMIB_NOBORDER` only when the legacy option is enabled. With the option off
  they draw the standard bordered selection using the unchanged row rect, so the
  border overlaps the bottom gridline exactly as in the other views. A developer-only
  `KEEP_SELECTION_BORDER_CLEAR_OF_GRIDLINE` const (default `FALSE`) allows shortening
  the rect by 1 px at the bottom for experimentation without changing the default.

Other `DrawExplorerItemSelection` users (Preferences, shortcuts, Gantt, Workload,
Kanban) are unchanged.

## Files

- `Core/Shared/GraphicsMisc.h` — added `GMIB_NOBORDER`.
- `Core/Shared/GraphicsMisc.cpp` — borderless fill branch and classic border suppression.
- `Core/ToDoList/TDLTaskCtrlBase.h` / `.cpp` — legacy borderless selection flag,
  setter and conditional `GMIB_NOBORDER`.
- `Core/ToDoList/ToDoCtrl.h` / `.cpp` — task-tree setter.
- `Core/ToDoList/TabbedToDoCtrl.h` / `.cpp` — apply to the List View control too.
- `Core/ToDoList/PreferencesUIPage.h` / `.cpp` — Legacy group option, persistence and tooltip.
- `Core/ToDoList/PreferencesDlg.h` — forwarding getter.
- `Core/ToDoList/TDCToDoCtrlPreferenceHelper.cpp` — apply the preference to tasklists.
- `Core/ToDoList/ToDoList.rc`, `Core/ToDoList/resource.h` — checkbox, tooltip and
  dialog height for the extra Legacy row.

## Risks

- With the option enabled, selected rows are a flat light blue fill without the
  theme's rounded outline; text colours are unchanged.
- The fill still covers the horizontal gridline at the bottom of the selected row
  in legacy mode, as before; only the overlapping dark outline is removed.
- With the option disabled (default), tasklist selection matches the other views.

## Verification

- `BuildFast.bat` succeeded (Core Debug).
- Check a selected task in Tree and List views, focused and unfocused, in light and
  dark mode, with gridlines enabled and disabled, with `LegacyBorderlessSelection`
  off (bordered) and on (borderless).
