# UI guidelines and verification notes

> Scope: practical guidance for MFC controls, toolbars, icons and pointer-free UI
> verification in `Core/ToDoList` and `Core/Shared`. General build, assertion-log and
> process rules remain in [AGENTS.md](../AGENTS.md).

## Toolbar and control layout

### Separators and dynamic-width placeholders

All toolbar separators share `ID_SEPARATOR` (`0`). APIs that identify a toolbar item by
command ID — notably `CEnToolBar::SetItemWidth` / MFC `SetButtonInfo` when the target is
a separator — can resize the **first** separator instead of the intended one when more
than one separator exists (`Core/Shared/EnToolBar.cpp`, `SetItemWidth`; `InsertSeparator`
creates separators with `ID_SEPARATOR`).

- Use a placeholder **button** with a unique command ID for dynamic widths, not a
  separator. The pane Simple Text toolbar's Markdown style-combobox placeholder is an
  example (`Core/ToDoList/TDLCommentsCtrl.cpp`, `ID_MARKDOWNSTYLEPLACEHOLDER`).
- Avoid index-based `SetButtonInfo` workarounds for separators unless verified against
  the toolbar control; a placeholder button with a unique command ID avoids the shared
  separator ID entirely.
- Re-apply dynamic item widths before `CEnToolBar::Resize`/layout, because the toolbar
  recalculates row wrapping from current item rectangles (`EnToolBar.cpp`,
  `EstimateRowsRequired`).

### Visibility and delayed layout

A child window's `IsWindowVisible()` is `FALSE` while any ancestor is hidden, even after
`ShowWindow(SW_SHOW)` on the child itself. Use the control's `WS_VISIBLE` style bit
(`GetStyle() & WS_VISIBLE`) for internal state checks.

Controls created or configured during dialog initialization can be laid out before their
pane is visible. Re-apply layout in `OnShowWindow` and `OnSize` (and before showing the
pane) so widths and positions are correct for both startup and runtime mode switches.
For example, `CTDLCommentsCtrl::OnShowWindow`/`LayoutComments` re-apply the Markdown
style placeholder width and combobox placement.

### Runtime button insertion/removal

When removing and re-inserting toolbar buttons at runtime, preserve the original
`TBBUTTON` command/style/image (`GetButton`/`InsertButton`) and refresh button states
after insertion so checked/enabled states are correct. `CTDLCommentsCtrl` uses this for
the Markdown-only and editor-only toolbar sections.

## Toolbar image strips and icons

- `IDB_APP_TOOLBAR_STD` (`Core/ToDoList/ToDoList.rc`) is a 16×16-cell 24bpp strip with
  `#FF00FF` as the transparent colour. `CTDCImageList::LoadDefaultImages` assigns image
  keys sequentially from `200`.
- Appending an icon requires both widening the bitmap and adding the matching command ID
  to `CTDCMenuIconMgr::Populate` (`Core/ToDoList/TDCMenuIconMgr.cpp`) in the same order.
  The command-list length and bitmap image count must match, or
  `CMenuIconMgr::AddImages`/`CTDLToolbarBuilder::Build` assert and icons silently
  disappear.
- Draw straight borders/lines on the pixel grid (crisp 1px where intended) and use
  anti-aliasing for curves. Keep `Core/ToDoList/res/app_toolbar.bmp` untouched; it is the
  legacy 16-colour strip.
- After changing the bitmap or `ToDoList.rc`, force a resource rebuild (delete the
  generated `.res`) and verify the embedded strip dimensions before testing UI; see the
  resource note in [AGENTS.md](../AGENTS.md).

## Manual UI checks without moving the mouse

- Prefer an isolated copy of the tasklist in a temp folder and programmatic inspection.
  `PrintWindow(hwnd, hdc, 2)` captures a window including child controls;
  `GetWindowRect` and pointer-free toolbar messages such as `TB_BUTTONCOUNT` work
  cross-process.
- Do **not** send pointer-bearing toolbar messages (`TB_GETITEMRECT`, `TB_GETBUTTON`) to
  another process; the pointer is not marshalled and can return garbage or hang the test.
  Inspect layout via screenshots and window rectangles instead.
- Check both the no-argument startup state (saved debug INI/`LastActiveFile`) and a
  runtime mode/format switch when a change affects initial layout.
- A mouse-moving `-ui` harness run is a separate step: follow the mandatory alert rules
  in [AGENTS.md](../AGENTS.md) and do not start it unless the user has acknowledged that
  the machine is free.
