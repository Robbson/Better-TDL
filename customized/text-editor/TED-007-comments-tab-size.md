# TED-007: Configurable tab size for the comments editor and Markdown code blocks

Status: **Done** (implemented, built and covered by `TDLTest`; interactive check pending)

## Goal

Make the comments editor's tab width a user preference instead of a hard-coded two
characters, and use the same width when expanding tabs in Markdown code blocks.

- Preference: **Preferences > User Interface > General > Task Comments > Tab size**
  (`1`–`16`, default `2`).
- The setting controls:
  - the RichEdit tab stops of the comments editor;
  - spaces inserted by `Tab` in spaces-indent mode and the amount removed by `Shift+Tab`;
  - the automatic indent level copied by `Enter`;
  - the width used when `Tab` advances to the next tab stop;
  - tab expansion inside Markdown fenced/indented code blocks in the preview.

## Upstream starting point

`CUrlRichEditCtrl::OnSetFont` set tab stops every two characters and carried a TODO to
make the width configurable. `CTDLSimpleTextContentCtrl` used a file-local
`TAB_WIDTH = 2` for space indentation, `Shift+Tab` and tab-stop alignment. The C#
Markdown converter expanded code-block tabs with `CodeTabWidth = 2`.

## What changed

Files:

- `Core/Shared/UrlRichEditCtrl.h/.cpp`
- `Core/ToDoList/TDLSimpleTextContentCtrl.h/.cpp`
- `Core/ToDoList/TDCSimpleTextContent.cpp`
- `Core/ToDoList/TDLCommentsCtrl.cpp`
- `Core/Markdown/TDLMarkdown/MarkdownConverter.cs`
- `Core/Markdown/TDLMarkdownBridge/TDLMarkdownBridge.cpp`
- `Core/ToDoList/PreferencesUIPage.h/.cpp`
- `Core/ToDoList/ToDoList.rc`, `Core/ToDoList/resource.h`
- `Core/TDLTest/TDLSimpleTextContentCtrlTest.cpp/.h`,
  `Core/TDLTest/PreferencesTest.cpp/.h`

Implementation:

1. `CTDLSimpleTextContentCtrl::SetTabSize()`/`GetTabSize()` store the app-wide tab width,
   clamped to `1`–`16` with a default of `2`. The static value is loaded from
   `[Preferences] CommentsTabSize` in both `CTDLSimpleTextContentCtrl::LoadPreferences()`
   and `CTDCSimpleTextContent::LoadPreferences()`.
2. `CUrlRichEditCtrl::GetTabWidth()` is virtual (default `2`); the simple-text control
   overrides it with the configured value. `ApplyTabStops()` computes the stop spacing
   from that value and keeps the existing `dxStartIndent` compensation so width `2`
   behaves exactly as before.
3. `RefreshTabStops()` reapplies the stops to all paragraphs (selecting all, applying
   `PARAFORMAT2` and restoring the selection) and is called when the preference changes
   and after `WM_SETTEXT`, so loaded comments and existing comments both pick up the new
   width. `CUrlRichEditCtrl` remembers the last font supplied via `WM_SETFONT` because
   RichEdit does not reliably answer `WM_GETFONT`.
4. Auto-indent, `Shift+Tab` and tab-stop alignment in `CTDLSimpleTextContentCtrl` use
   `GetTabSize()` instead of `TAB_WIDTH`.
5. `MarkdownConverter.ToHtml()` accepts a `tabWidth` parameter and passes it to the
   code-block tab expander. The native bridge exports `TDLMarkdownToHtmlEx()` with the
   extra width parameter while keeping the old `TDLMarkdownToHtml()` export (width `2`)
   for compatibility. `CTDLCommentsCtrl::ConvertMarkdownToHtml()` calls the new export
   when present and falls back to the old one.
6. The preference is shown in **Task Comments** as a spin/edit control with a tooltip.
   `CPreferencesUIPage` loads/saves `[Preferences] CommentsTabSize` clamped to `1`–`16`.

## Risks

- `CUrlRichEditCtrl::RefreshTabStops()` selects all text briefly to apply paragraph
  formatting; selection notifications may fire during a preference change. The selection
  is restored afterwards.
- RichEdit only honours 32 explicit tab stops; after those it reverts to its own default
  behaviour. This is an existing RichEdit limitation.
- An older `TDLMarkdownBridge.dll` without `TDLMarkdownToHtmlEx` still works but expands
  code-block tabs at width `2`.

## Tests

- `CTDLSimpleTextContentCtrlTest::TabSize`: clamps the value, checks spaces-mode
  indentation at width `4`, and verifies RichEdit tab-stop geometry at width `4`.
- `CPreferencesTest::CommentTabSize`: default, round-trip and clamping of the preference.
- Existing `TabStopAlignment` and `SpaceIndent` tests continue to pass with the default
  width `2`.
