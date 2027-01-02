# UI-025 — Borderless tasklist selection band

## Goal

Match the old (6.8.10) tasklist selection look more closely by removing the 1 px
outline around the selected task row. The current custom-drawn tasklist uses the
Windows `Explorer::ListView` `LIS_MORESELECTED` theme state, which paints a light blue
fill with a dark outline. The outline's bottom edge overlaps the horizontal gridline
below the selected task.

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
- Passed `GMIB_NOBORDER` for both tasklist selection call sites: the attribute columns
  (`OnListCustomDraw`) and the task title (`OnPostPaintTaskTitle`).

Other `DrawExplorerItemSelection` users (Preferences, shortcuts, Gantt, Workload,
Kanban) are unchanged.

## Files

- `Core/Shared/GraphicsMisc.h` — added `GMIB_NOBORDER`.
- `Core/Shared/GraphicsMisc.cpp` — borderless fill branch and classic border suppression.
- `Core/ToDoList/TDLTaskCtrlBase.cpp` — pass `GMIB_NOBORDER` for tasklist selection.

## Risks

- Selected rows are now a flat light blue fill without the theme's rounded outline;
  text colours are unchanged.
- The fill still covers the horizontal gridline at the bottom of the selected row, as
  before; only the overlapping dark outline is removed.

## Verification

- `BuildFast.bat` succeeded (Core Debug).
- Check a selected task in Tree and List views, focused and unfocused, in light and
  dark mode, with gridlines enabled and disabled.
