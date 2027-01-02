# TED-006: Simple Text display modes toolbar and Markdown preview

| Field | Value |
|---|---|
| Status | **Done** (Plain Text and Markdown modes, pane toolbar and preview implemented; Read Mode removed from the toolbar) |
| Upstream baseline | ToDoList 9.3.DP7 |
| Scope | `Core/ToDoList` (`TDLCommentsCtrl`, `TDLSimpleTextContentCtrl`, `TDCSimpleTextContent`, `TDLToolbar`, comments pane), optional new core helper DLL, shared legacy IE browser control |
| Related | [index.md](../index.md), [TED-001](../text-editor/TED-001-comments-toolbar-in-main-toolbar.md), [TED-004](TED-004-comments-auto-indent.md), [TED-005](TED-005-comments-display-toggles.md), [UI-006](../ui/UI-006-toolbar-architecture.md), [GEN-004](../general/GEN-004-webview-based-ui-extensions.md) |

## Goal

Extend the built-in `PLAIN_TEXT` comments editor so it stays the default content type for
every task, while gaining selectable display modes from its own toolbar above the editor:

1. **Plain Text** - the current editable comments editor.
2. **Read Mode** - a variation of the Plain Text view with display/read-only adjustments.
   Deferred and disabled for now; more research is required.
3. **Markdown** - a read-only preview of the plain text interpreted as Markdown.

Markdown is parsed with **Markdig** (project dependency, not a committed binary) and the
resulting HTML is rendered by the legacy IE/MSHTML control for the first iteration.
Syntax highlighting in the normal plain-text view is explicitly not a priority.

The `PLAIN_TEXT` content format ID and stored `.tdl` data remain unchanged. The feature
must still work with no plugins installed, must keep the main toolbar independent, and must
not change HTML export or search/clipboard semantics.

## Decisions recorded (2026-12-20)

- Use the recommended **pane-owned toolbar** in `CTDLCommentsCtrl`; it is independent of
  the main toolbar and the hidden legacy comments pane toolbar.
- The pane toolbar has three independent toggle buttons in the order **Plain Text**,
  **Read Mode**, **Markdown**, followed by a **separator** so future buttons can be grouped
  separately.
- There is no toggle-button-group/radio-group widget in the current toolbar stack, and a
  combo box is rejected because it always costs two clicks. Use simple check-marked
  buttons; enforce mutual exclusion in code.
- **Read Mode** is only a variation of the plain-text editor and can be disabled right now
  (not mandatory, needs research).
- Use **Markdig** for Markdown parsing.
- Prefer a **package-manager project dependency** (NuGet / `PackageReference`) over a
  binary committed to the repository, unlike the existing Markdown plugin.
- **Legacy IE/MSHTML** rendering is sufficient for the first preview implementation.
- Use Markdig's configurability/extensibility rather than the plugin's fixed pipeline and
  baked-in styling. In particular, TDL's custom bullet prefixes such as `-> ` must be
  handled by Markdig like normal `- ` list items.
- Styling of the preview must follow the app theme/font, not fixed CSS.
- Syntax highlighting in the normal text view is out of scope for now.

Follow-up decisions (also 2026-12-20):

- Mode is persisted **per tasklist** under `FileStates\<tasklist>` (`SimpleTextMode`).
- Markdown is read-only preview; URLs remain clickable.
- Read-only tasks behave as before for Simple Text (no preview side effects on task
  read-only state).
- Raw HTML is allowed in Markdown preview for now.
- Default preview style should be GitHub-like, including tables.
- Word Wrap and Show All Characters move from the main toolbar into the new pane
  toolbar; date/time buttons are not added there.
- Spell-check applies only in the editor, not the preview.
- Quick Find highlighting in Markdown preview is deferred; revisit later.
- The old pane toolbar (`m_toolbar`) is repurposed; its old date/time controls are not
  restored because they live in the main toolbar/menu.

## Findings: the three original questions

### 1. Can Simple Text have its own toolbar independent of the main toolbar?

Yes. Because `PLAIN_TEXT` is built into the application rather than a plugin, the pane and
the control can cooperate directly. No plugin ABI change is required for this feature.

Facts:

- `CTDLCommentsCtrl` is the comments pane. It owns the layout, creates the content control
  for the selected format as a child window (`IDC_CTRL`) via
  `CContentMgr::CreateContentControl(...)`, and calculates its rectangle in
  `CalcCommentsCtrlRect()` (`Core/ToDoList/TDLCommentsCtrl.cpp:343-397`).
- The old pane toolbar (`m_toolbar`, `IDR_COMMENTS_DATETIME_TOOLBAR`, the `bShowToolbar`
  ctor flag) is still present (`Core/ToDoList/TDLCommentsCtrl.cpp:43-68`, `:125-146`), but
  `CToDoCtrl` creates the comments pane with no label, no pane toolbar and no visible
  format combo (`Core/ToDoList/ToDoCtrl.cpp:260-265`). Only the preferences default-task
  dialog also constructs `CTDLCommentsCtrl` (`Core/ToDoList/PreferencesTaskDefPage.cpp:50`,
  `:155`), so a new toolbar must be opt-in for task views and stay out of that dialog.
- `IContentControl` has no toolbar or capability hook. It is a fixed, versioned C++ vtable
  (`ICONTENTCTRL_VERSION = 3`, checked by equality in `CreateContentInterface()`;
  `Core/Interfaces/IContentControl.h:23`, `:75-93`). Adding virtuals requires bumping the
  version and updating every content plugin bridge.
- `PLAIN_TEXT` is inserted directly into `CTDCContentMgr` at index 0
  (`Core/ToDoList/TDCContentMgr.cpp:29-50`) and its `IContent::CreateCtrl` directly
  constructs `CTDLSimpleTextContentCtrl` (`Core/ToDoList/TDCSimpleTextContent.cpp:50-62`).
  Both classes are in-process and can be extended without touching `IContentControl`.
- UI-006 phase 4 already plans to move the comments content-format combo back above the
  editor (`customized/ui/UI-006-toolbar-architecture.md:185-193`, `:374-377`). The pane
  should therefore be prepared to host a format row plus the Simple Text mode toolbar
  without duplicating the combo in the main toolbar.
- Existing comments toolbar commands are frame commands gated on
  `tdc.IsCommentsSimpleText() && tdc.HasFocus(TDCSF_COMMENTS)`
  (`Core/ToDoList/ToDoListWnd.cpp:14777-14803`; helpers at
  `Core/ToDoList/ToDoCtrl.h:420-428`). `CEnToolBar::OnUpdateCmdUI` deliberately does not
  disable buttons for non-frame parents (`Core/Shared/EnToolBar.cpp:257-266`), so a pane
  toolbar needs correct command targets and update handlers.

Options considered:

| Option | Placement | Assessment |
|---|---|---|
| **Pane-owned toolbar in `CTDLCommentsCtrl`** | Sibling above the editor | **Recommended.** Fits the pane's layout and the planned UI-006 comments bar; no plugin ABI change; toolbar is naturally per task view and per active format. |
| Composite `PLAIN_TEXT` control | Container HWND inside `CTDCSimpleTextContent::CreateCtrl` hosting toolbar + RichEdit + preview | Self-contained per content type, but requires forwarding the whole `IContentControl` surface and refactoring the existing RichEdit-derived class. Larger diff for no phase-1 benefit. |
| New optional capability interface | Pane queries a separate interface/export beside `IContentControl` | Right long-term extension point if third-party formats need toolbars, but unnecessary for the built-in default and adds contract work now. |

### 2. How to extend Simple Text (Markdown preview, Read Mode, highlighting)

`PLAIN_TEXT` stores only plain text. `CTDLSimpleTextContentCtrl::GetContent()` returns `0`
and `SetContent()` returns `false`, so there is no binary payload; the text path is
`GetTextContent`/`SetTextContent` (`Core/ToDoList/TDLSimpleTextContentCtrl.cpp:381-389`).
The format ID is the literal `"PLAIN_TEXT"` (`Core/ToDoList/TDCSimpleTextContent.cpp:33-37`).

Consequences:

- The new capabilities should be **display modes of `PLAIN_TEXT`**, not a new content
  format. This preserves every task's stored format, avoids a data migration, keeps
  older builds able to open the tasklist, and avoids creating `customComments` data that
  would change HTML export behavior.
- Mode state must be **UI state in preferences**, not task data. It must not mark tasks
  modified or create undo entries. Existing display toggles (`WordWrap`, `ShowAllChars`)
  use per-tasklist keys under `FileStates\<tasklist>` via
  `CTDLSimpleTextContentCtrl::SavePreferences`/`LoadPreferences`
  (`Core/ToDoList/TDLSimpleTextContentCtrl.cpp:788-810`) and
  `CTDLCommentsCtrl::GetPreferencesKey()` (`Core/ToDoList/TDLCommentsCtrl.cpp:682-708`).
  The mode should follow that pattern unless a per-application preference is chosen
  instead (see open questions).
- Display orientation uses the existing message pattern (`WM_SETWORDWRAP`/`WM_GETWORDWRAP`/
  `WM_SETSHOWALLCHARS`/`WM_GETSHOWALLCHARS`, `Core/ToDoList/TDLSimpleTextContentCtrl.h:20-24`)
  and the `IsSimpleTextContent()` gate in `CTDLCommentsCtrl`
  (`Core/ToDoList/TDLCommentsCtrl.cpp:544-578`).

#### Syntax highlighting (not a priority)

The editor already uses `RichEdit50W` from `msftedit.dll`, with `RichEdit20W` as fallback
(`Core/Shared/RichEditBaseCtrl.cpp:143-147`, `Core/Shared/RichEditHelper.cpp:159-170`), so
character formatting (`EM_SETCHARFORMAT` / TOM) is available without a new engine. If it is
implemented later, a formatting pass can follow the auto-indent pattern in
`CTDLSimpleTextContentCtrl.cpp:958-1060` (event mask off, `CRePauseUndo`, preserve
selection/scroll, clear the undo buffer for programmatic formatting via
`m_bClearUndoAfterAutoIndent`, avoid paragraph-format conflicts with `PFM_OFFSET`).
Do not put this in phase 1.

#### The plugin interface distinction

The existing Markdown plugin does **not** implement only `IContentControl`. A content DLL
exports `CreateContentInterface()` returning `IContent` (format metadata, factory,
preferences, `ConvertToHtml`), and `IContent::CreateCtrl()` returns a widget implementing
`IContentControl`. The Markdown bridge has both `CMDContentBridge : IContent` and
`CMDContentControlBridge : IContentControl`
(`Plugins/ContentControl/MDContentControl/MDContentControlBridge/MDContentControlBridge.h:14`,
`:51`). The built-in Simple Text follows the same split: `CTDCSimpleTextContent : IContent`
and `CTDLSimpleTextContentCtrl : IContentControl`.

### 3. `ConvertToHtml()` and the HTML rendering engine

**`ConvertToHtml()` does not render the comments editor.** It is an export conversion
callback:

- `IContent::ConvertToHtml` (`Core/Interfaces/IContentControl.h:141-144`) is called only
  from `CContentMgr::ConvertContentToHtml` (`Core/Interfaces/ContentMgr.cpp:245-266`).
- Its only core caller is the task export path when the export filter requests
  `TDCA_HTMLCOMMENTS` (`Core/ToDoList/ToDoCtrlDataUtils.cpp:5296-5333`), feeding HTML
  export (`Core/ToDoList/TaskListHtmlExporter.cpp:526-528`), Copy as HTML and IE-based
  printing (`Core/ToDoList/ToDoListWnd.cpp:7937`).
- For `PLAIN_TEXT`, `ConvertToHtml` returns `0` (`Core/ToDoList/TDCSimpleTextContent.cpp:74-78`)
  and the export path only calls it with `customComments`, which is empty for plain text.
  Plain-text comments deliberately continue through the text-comments path. Changing this
  would alter HTML export of every existing plain-text task and is out of scope unless
  made explicitly opt-in.

The renderer actually used by each content type:

| Content / UI | Engine | References |
|---|---|---|
| `PLAIN_TEXT` (Simple Text) | Native Windows RichEdit 5.0 `RichEdit50W` (`msftedit.dll`), fallback `RichEdit20W` | `Core/Shared/RichEditBaseCtrl.cpp:143-147`, `Core/Shared/RichEditHelper.cpp:159-170`, `Core/ToDoList/TDLSimpleTextContentCtrl.h:29` |
| RTF (built-in `RTFContentCtrl` DLL) | `CRulerRichEdit : CUrlRichEditCtrl` (RichEdit); RTF-to-HTML via `CRtfHtmlConverter` for export | `Core/RTFContentCtrl/RulerRichEdit.h:19`, `Core/RTFContentCtrl/RTFContentCtrl.cpp:93-146` |
| HTML content plugin | .NET WinForms `WebBrowser`/`WebBrowserEx` + `Microsoft.mshtml` = legacy IE/MSHTML/Trident | `Plugins/ContentControl/HTMLContentControl/HTMLContentControlCore/TDLHtmlEditorControl.cs:93-97`, `:335` |
| Markdown content plugin | .NET WinForms `RichTextBox` for input plus `System.Windows.Forms.WebBrowser` for preview = legacy IE/MSHTML/Trident | `Plugins/ContentControl/MDContentControl/MDContentControlCore/MDContentControlForm.Designer.cs:40`, `:142-154`; `MDContentControlForm.cs:452-468` |
| App browser dialogs (help, HTML export, IE print) | `CWebBrowserCtrl` wrapper for the Microsoft Web Browser (IE) ActiveX control | `Core/Shared/WebBrowserCtrl.h:15-38`, `Core/Shared/BrowserDlg.cpp:178-183`, `Core/ToDoList/TDLBrowserDlg.cpp:24-51` |

So yes: the Markdown plugin does its own preview inside the plugin using the WinForms
`WebBrowser`, which is the old IE/MSHTML engine (not Chromium). It converts Markdown with
Markdig (`MDContentControlForm.cs:122-185`), writes a temporary HTML page and navigates
the browser to it (`MDContentControlForm.cs:452-468`). The host application only embeds
the plugin's HWND.

There is no WebView2, CEF or Chromium anywhere in the repository. `GEN-004` records the
legacy IE control as the app's only browser host and WebView2 as a proposed future
capability with runtime detection and airspace trade-offs
(`customized/general/GEN-004-webview-based-ui-extensions.md:23-31`, `:94-127`). The HTML
exporter sets `X-UA-Compatible: IE=edge` to get the best available IE document mode
(`Core/ToDoList/TaskListHtmlExporter.cpp:69`). Legacy IE is acceptable for this feature's
first iteration, subject to its old CSS/DOM limitations (no modern flexbox/grid, scripts
must be avoided/sanitized).

The existing Markdown plugin also shows why this feature is different: it starts from a
minimal pipeline (`new MarkdownPipelineBuilder().UseAdvancedExtensions().Build()`,
`MDContentControlForm.cs:127`), uses fixed CSS in `m_BaseStyle` plus a small font-based
style (`:577-597`), always uses a `SplitContainer` (`:700-713`) and hides the input pane
only in read-only mode (`:427-445`). The built-in Simple Text preview needs a dedicated,
configurable pipeline and theme-driven page CSS instead.

## Recommended design

### 1. Mode model and state

- Introduce a mode enum, e.g. `TDCSIMPLETEXTMODE`:
  `STPM_PLAINTEXT`, `STPM_READMODE` (reserved/deferred), `STPM_MARKDOWNPREVIEW`.
- Recommend: `CTDLCommentsCtrl` owns the pane's active mode and coordinates the editor
  and preview presentation; `CTDLSimpleTextContentCtrl` remains the plain-text editor and
  can receive mode/read-only-related messages where needed.
- Persist the mode as UI state (recommended per tasklist under
  `FileStates\<tasklist>`, consistent with `WordWrap`/`ShowAllChars`; default Plain Text).
  Do not write mode into task fields or `customComments`.
- Only apply modes when the current content format is `PLAIN_TEXT`
  (`IsSimpleTextContent()`). Format changes recreate the content control in
  `CTDLCommentsCtrl::UpdateControlFormat()`; the pane must re-evaluate toolbar visibility
  and reapply the stored mode afterward.
- Mode switching must not modify the text, selection, undo history or task modified flag.
  Switching back from Markdown restores the plain-text editor with its caret/selection
  intact. The RichEdit content control stays alive while the preview is shown (hidden
  rather than destroyed) so `GetContent`/`SetContent`, undo and update paths keep working.

### 2. Pane toolbar

- Add a second toolbar to `CTDLCommentsCtrl` (separate member from the legacy date/time
  `m_toolbar`, e.g. `m_toolbarSimpleText`), created as a child of the pane with theme
  background/hot colours and `CToolbarHelper` tooltips. Exclude it from background erase
  alongside the existing children (`TDLCommentsCtrl.cpp:259-281`).
- Layout in `OnSize`/`CalcCommentsCtrlRect`: reserve rows in this order: optional format
  combo row (if/when UI-006 phase 4 re-enables it), mode toolbar row (only when
  `PLAIN_TEXT` and enabled), then the content/preview area. The current task-view instance
  has the format combo hidden (`ToDoCtrl.cpp:260-265`), so phase 1 shows only the mode
  toolbar row when active. Make the toolbar opt-in via a constructor flag (or parent
  role) so `CPreferencesTaskDefPage`'s default-task comments pane does not show it.
- Build it with the UI-006 phase 1 spec machinery (`TDCTOOLBARITEM`/`TDCTOOLBARSPEC` and
  `CTDLToolbarBuilder::Build`, `Core/ToDoList/TDLToolbar.h:12-53`,
  `TDLToolbar.cpp:134+`) rather than a resource `TOOLBAR`. Define a Simple Text mode spec
  with three command items followed by a separator (`{ 0 }`), e.g.:
  `Plain Text`, `Read Mode`, `Markdown`, separator. The separator leaves room for later
  buttons (for example Display toggles or date/time).
- No combo box and no radio-group widget. Use three check-type toolbar buttons
  (`CCmdUI::SetCheck` in update handlers); the handlers enforce mutual exclusion so only
  the active mode is checked. Initially, with Read Mode disabled, the Read Mode button is
  disabled or hidden (see open question) while its command ID/state remain reserved.
- **Update-UI trap to avoid:** the mode buttons must remain enabled while their pane is
  displaying `PLAIN_TEXT` even when the preview/IE child has focus. Do not gate them on
  `HasFocus(TDCSF_COMMENTS)` like the frame's existing Word Wrap / Show All Characters
  handlers (`ToDoListWnd.cpp:14789-14803`), otherwise a user in Markdown preview could not
  switch back. For non-`PLAIN_TEXT` formats the mode buttons are hidden/disabled.
- Commands can be handled in `CTDLCommentsCtrl` (pane-local routing from the toolbar) and
  forward state to the editor/preview, or be routed through `CTDCSimpleTextContentCtrl`
  using its `ID_COMMENTS_*` command range (`TDLSimpleTextContentCtrl.cpp:310-311`). Keep
  command IDs in the free block of the comments command IDs (`Core/ToDoList/resource.h`
  around `ID_COMMENTS_*` / `ID_COMMENTS_LAST`) and add string-table tooltips/menu entries
  following TED-005. Handlers must work for every task view, not only the active tab, and
  no task data/undo is touched.
- Icons: add images to the shared `CTDCImageList` source following TED-005/UI-006 rules
  (append to `IDB_APP_TOOLBAR_STD` so existing positional keys stay stable; keep the old
  16-colour `app_toolbar.bmp` untouched; keep `CTDCMenuIconMgr` indices/images in sync if
  menu entries are added). New tooltips need `STRINGTABLE` entries keyed by command ID.
- Handle themes, high-DPI image scaling and narrow-pane wrapping. `CTDLCommentsCtrl`
  already receives `CUIThemeFile` via `SetUITheme` (`TDLCommentsCtrl.cpp:469-498`);
  apply its toolbar colours and rebuild/scale the bar on theme/DPI changes.

### 3. Read Mode (deferred, disabled)

Read Mode is a variation of plain text, not a separate content format. The likely
modifications are a read-only/display presentation (no editing, caret/selection handling,
possibly different interaction with links/spell-check). It must compose with the existing
task read-only state (`m_bReadOnlyComments`, `SetCtrlStates`,
`Core/ToDoList/TDLCommentsCtrl.cpp:176-211`; `CTDLSimpleTextContentCtrl.cpp:391-396`) by
adding a display-only flag rather than overwriting the task's read-only state. Detailed
behaviour and the definition of "special read mode" need research; in phase 1 the button
is disabled/hidden and the command is reserved.

### 4. Markdown parsing with Markdig

#### Pipeline and behaviour

- Use a configurable `MarkdownPipeline` instead of the plugin's fixed
  `UseAdvancedExtensions()` call. Enable only the extensions needed for comment content
  (for example tables/task lists/autolinks) and disable raw HTML or sanitize the output,
  because the preview is rendered in IE (never allow script execution).
- **Line breaks:** comments users press Enter expecting a visible line break. Enable
  Markdig's soft-line-break-as-hard-break option (for example
  `UseSoftlineBreakAsHardlineBreak`) unless a different policy is decided; document this in
  the preview settings/help.
- **Non-ASCII text:** preserve Unicode rather than escaping it, matching the plugin's
  `UseNonAsciiNoEscape` renderer setting (`MDContentControlForm.cs:175-184`).
- **Links:** intercept preview navigation. TDL task links (`tdl://` / `.tdl`) should
  select the task in the app (reuse the `TDCTASKLINK`/`WM_TDCM_SELECTTASK` handling in
  `Core/ToDoList/TDLBrowserDlg.cpp:31-50`); external URLs should open externally rather
  than navigate inside the embedded preview (as the Markdown plugin does in
  `MDContentControlForm.cs:490-501`).
- Keep `CTDCSimpleTextContent::ConvertToHtml` returning `0`; preview conversion is a
  separate, UI-only operation and must not silently change HTML export.

#### Custom bullet prefixes

TDL's bullet prefixes are user-configurable: defaults are `"- "`, `"-> "`, `"=> "`
(`Core/ToDoList/TDLSimpleTextContentCtrl.cpp:72-109`) and are loaded from
`Preferences\CommentBulletPrefixes` (`Core/ToDoList/TDCSimpleTextContent.cpp:94-107`).
Auto-indent uses them for hanging indentation, but Markdown only knows standard list
markers.

Markdig should treat a line starting with an indentation plus one of these prefixes as a
list item, rendered like a `- ` item:

- Preferred: a Markdig extension/parser stage that maps configured TDL bullet prefixes to
  standard Markdig list items (or a source-normalising preprocessing extension that
  rewrites line-leading custom prefixes to `- ` before `Markdown.Parse`). Pass the current
  prefix array from `CTDLSimpleTextContentCtrl::GetBulletPrefixes()` (sort longest prefix
  first; preserve leading indentation and nesting so Markdig builds the correct list
  structure).
- Must not rewrite text inside fenced code blocks or other code contexts, must not match
  prefixes in the middle of a line, and must preserve normal Markdown list markers and
  continuation lines. TDL auto-indent uses spaces/tabs of width `TAB_WIDTH = 2`
  (`TDLSimpleTextContentCtrl.cpp:48-49`); verify that indentation produced by auto-indent
  does not accidentally become a Markdig code block or break list continuation.
- Changing the bullet-prefix preference should invalidate/regenerate the preview. The
  custom prefixes are app preferences, not per-tasklist state.

#### Markdig integration and dependency management

Markdig is a .NET library; the native MFC core cannot link it directly. Recommended
approach:

1. Add a small built-in helper assembly/ DLL (for example a C++/CLI bridge plus an
   SDK-style managed project) that references **Markdig from NuGet** using
   `PackageReference` with a pinned version. No Markdig binary is stored in the repository.
   The C#/SDK project can carry the `PackageReference`; the C++/CLI shim exposes a tiny
   native C API (convert Markdown text + custom bullet prefixes + options -> UTF-16 HTML)
   to the core, or a C# library exposes an API consumed by the C++/CLI shim.
2. Keep it **lazily loaded** on first Markdown preview so Plain Text users pay no CLR
   startup cost. It is a built-in helper, not a content plugin: do not export
   `CreateContentInterface`/`GetInterfaceVersion`, so the plugin scanner ignores it.
   Verify no side effects if the content scanner probes it (`IsContentDll` calls
   `LoadLibrary`).
3. Target the same runtime family as the existing plugin bridges (.NET Framework 4.8,
   x86/Win32) so it runs on supported Windows machines. If the helper or CLR is missing,
   degrade gracefully: disable/hide the Markdown button or show a clear message and keep
   Plain Text working.
4. Build integration: the root scripts call MSBuild directly without a restore step
   (`BuildDebug.bat:44`, `BuildRelease.bat`), and no `PackageReference`/NuGet restore is
   currently configured in the repository (the existing Markdown plugin uses a committed
   DLL via `HintPath`, `MDContentControlCore.csproj:41-42`, and copies it in a post-build
   event, `:138`). Add a restore step (for example `msbuild /t:Restore` or the project's
   restore target in `FindTools.bat`/build scripts) and add the resulting helper/Markdig
   assemblies to release packaging (`BuildReleaseZip.bat` currently copies the plugin's
   `Markdig.dll` at line 248). Pin the package version and document offline restore
   expectations. Verify C++/CLI `PackageReference` support on the VS2022/v143 toolset; if
   not supported there, keep the `PackageReference` in an SDK-style C# library and
   reference that project from the C++/CLI bridge.
5. Alternatives rejected for this feature: reusing the existing Markdown plugin (it is a
   separate content format/HWND and does not preview arbitrary `PLAIN_TEXT` content),
   writing a native Markdown parser (user prefers Markdig), and adding WebView2 now
   (deferred per GEN-004; IE is accepted for the first step).

### 5. Preview presentation with legacy IE/MSHTML

- Host the IE/MSHTML control in the comments pane's content rectangle as a sibling of the
  RichEdit content control (recommended; smaller diff than refactoring
  `CTDLSimpleTextContentCtrl` into a container). Reuse the existing `CWebBrowserCtrl` /
  `CEnBrowserCtrl` wrapper (`Core/Shared/WebBrowserCtrl.h`, `Core/Shared/EnBrowserCtrl.h`)
  or wrap it in a small `CTDLMarkdownPreviewCtrl` that handles navigation/event sinks and
  link interception.
- When mode is Markdown: keep the RichEdit alive but hidden, show the preview control in
  the same rectangle, and generate HTML from the current plain-text content. When mode is
  Plain Text: hide the preview and show/focus the RichEdit with its previous caret and
  selection. Recreate/relayout both in `CTDLCommentsCtrl::OnSize`.
- Generate a complete HTML page: UTF-8/UTF-16 with explicit charset, the same
  `X-UA-Compatible: IE=edge` meta as the HTML exporter
  (`TaskListHtmlExporter.cpp:69`), and CSS generated from the current theme/font. Load it
  through a temporary file (as `MDContentControlForm.cs:452-468` and the ToDoList print
  paths do) or equivalent DOM injection. Navigate/update asynchronously; guard against
  out-of-order navigation and debounce updates. Do not create the browser until Markdown
  mode is first used, and destroy the temp file on pane destruction.
- Theme/font: `CTDLCommentsCtrl` already stores `CUIThemeFile m_theme` and the content
  font (`SetUITheme`/`SetContentFont`, `TDLCommentsCtrl.cpp:469-498`). Note
  `CTDLSimpleTextContentCtrl::SetUITheme` is currently a no-op
  (`TDLSimpleTextContentCtrl.cpp:783-786`), so the pane must regenerate the preview CSS
  from `UITHEME`/`CUIThemeFile` and the content font itself, including dark themes and
  high-DPI font changes (the existing simple-text control also exposes font preferences
  via `SetContentFont`). Avoid baked-in colours/sizes; provide sensible styles for
  headings, lists, code blocks, blockquotes, tables, links, and task links.
- Content synchronization: `CTDLCommentsCtrl::SetContent(...)` and
  `OnCommentsChange`/`WM_ICC_CONTENTCHANGE` are the update points
  (`TDLCommentsCtrl.cpp:399-413`, `:517-532`). The preview must also refresh when the task
  selection changes (`CToDoCtrl::UpdateComments` calls `SetContent` with the selected
  task's comments; multi-selection returns empty text,
  `Core/ToDoList/TDLTaskCtrlBase.cpp:6149-6156`), when switching tasklists/tabs, and when
  the mode is entered. Editing while preview is shown is not offered in phase 1 (read-only
  preview; return to Plain Text to edit); if later supported, guard the conversion against
  feedback loops.
- Focus/UI state: while preview is shown, mode buttons remain enabled; existing
  editor-only commands (insert date/time, Word Wrap, Show All Characters, Find, Undo/Redo)
  may be disabled because the RichEdit does not have focus. Consider how
  `CTDLCommentsCtrl::HasFocus()`/`TDCSF_COMMENTS` (`TDLCommentsCtrl.h:77`) and
  `CToDoCtrl` enable/disable paths should behave so task-level commands do not accidentally
  act on a hidden editor. Quick Find highlighting (TED-003) and spell-check are not
  available in the HTML preview (open question/risk). Preview should respect existing
  read-only/locked task states; it is display-only.
- Security/robustness: sanitize or reject raw HTML/scripts/active content before IE sees
  it; suppress script errors; prevent navigation inside the embedded browser; handle
  missing/broken preview control gracefully.
- Revisit in a later phase: WebView2 for modern CSS/JS and future editable Markdown
  (GEN-004), potentially replacing the IE preview without changing the toolbar or stored
  data.

### 6. Implemented changes (2026-12-20)

Files added/changed:

- Comments pane/editor: `Core/ToDoList/TDLCommentsCtrl.h/.cpp`,
  `Core/ToDoList/TDLSimpleTextContentCtrl.h/.cpp`, new
  `Core/ToDoList/TDLMarkdownPreviewCtrl.h/.cpp` (added to `ToDoListLib.vcxproj`).
  `TDLSimpleTextContentCtrl` posts `WM_SIMPLETEXT_STATECHANGE` to the pane when Word
  Wrap/Show All Characters change so the pane toolbar stays in sync even when toggled
  from the editor context menu.
- Toolbar/icons/resources: `Core/ToDoList/TDLToolbar.h/.cpp`
  (`GetSimpleTextToolbarSpec()`), `Core/ToDoList/TDCMenuIconMgr.cpp` (three new images
  appended to the icon command list so it matches the strip count),
  `Core/ToDoList/resource.h` (`ID_COMMENTS_MODE_PLAINTEXT/READMODE/MARKDOWN` =
  34167/34168/34169), `Core/ToDoList/ToDoList.rc` (tooltips),
  `Core/ToDoList/res/app_toolbar_std.bmp` (now 480x16; new icons 227-229 appended;
  `app_toolbar.bmp` unchanged).
- Main toolbar: `TDLToolbar.cpp` no longer lists Word Wrap/Show All Characters;
  `Core/ToDoList/ToDoListWnd.cpp` anchors the comments format combo after
  `ID_TOOLS_TOGGLECHECKIN` instead. Frame handlers and the editor context menu remain
  intact for menu/shortcut/custom-toolbar use.
- Host construction: `Core/ToDoList/ToDoCtrl.cpp` passes `bShowToolbar = TRUE` to
  `CTDLCommentsCtrl`; the preferences default-task pane keeps it `FALSE`.
- Markdig helper (new `Core/Markdown/`): `TDLMarkdown/TDLMarkdown.csproj` (SDK-style
  C# targeting `net462` with a NuGet `PackageReference` for Markdig **0.18.3**),
  `TDLMarkdown/MarkdownConverter.cs`, and
  `TDLMarkdownBridge/TDLMarkdownBridge.vcxproj` + `TDLMarkdownBridge.cpp` (C++/CLI
  bridge exporting `TDLMarkdownToHtml` as cdecl with a two-pass length query).
  Both projects are in `Core/ToDoList_Core.sln`; `ToDoList.vcxproj` has a build-only
  project reference to the bridge. `BuildDebug.bat`/`BuildRelease.bat` now pass
  `/restore`, and `BuildReleaseZip.bat` includes `TDLMarkdown.dll` and
  `TDLMarkdownBridge.dll` alongside `Markdig.dll` (already listed).
- Markdig 0.18.3 is pinned deliberately to match the existing Markdown plugin's
  `Markdig.dll` assembly version (0.18.3.0) because both are deployed to the shared
  app directory; upgrading Markdig requires updating both (or isolating versions) to
  avoid assembly binding conflicts. No Markdig binary is added to the repository.
- No changes to `TaskFile`, `TasklistSchemaDef`, `ToDoCtrlDataUtils` export, or the
  `.tdl` format version.

Behaviour details:

- The pane toolbar is built from `CTDLToolbarBuilder`/`GetSimpleTextToolbarSpec()`:
  Plain Text, Read Mode (disabled), Markdown, separator, Word Wrap, Show All
  Characters. It is visible only for `PLAIN_TEXT` task views and is opt-in via
  `bShowToolbar` (absent in preferences). The three mode buttons are check buttons
  with mutually exclusive state; mode UI handlers do not require `HasFocus(...)`, so
  the user cannot get trapped in preview because it has focus. `m_toolbar.ShowWindow`
  is kept but the preview uses raw `::ShowWindow`/`::DestroyWindow` on its HWND
  because the MFC browser wrapper unexpectedly detached its `m_hWnd` when its member
  `ShowWindow` was used.
- Mode is stored as `SimpleTextMode` at `FileStates\<tasklist>` (0 = Plain Text,
  2 = Markdown; 1 = Read Mode reserved and clamped to Plain Text on load). Only
  written when the current format is `PLAIN_TEXT` so other formats/other tasklist
  formats keep the stored mode. Default is Plain Text. Word Wrap/Show All Characters
  remain under `FileStates\<tasklist>\PLAIN_TEXT` as before.
- Markdown conversion uses
  `MarkdownPipelineBuilder().UseAdvancedExtensions().UseSoftlineBreakAsHardlineBreak().UseNonAsciiNoEscape().Build()`.
  Raw HTML is allowed. Custom TDL bullet prefixes come from
  `CTDLSimpleTextContentCtrl::GetBulletPrefixes()`; a line-leading configured prefix
  (optionally indented) is normalised to a Markdown `-` list item before Markdig
  parses it, while fenced code blocks are left untouched. This makes `-> item` and
  `=> item` render as list items (including nested items). The original bullet marker
  is emitted on each `<li>` as `data-bullet` (from the source line), allowing the CSS
  to display `->`, `=>` or `-` instead of a disc/hollow bullet; `Editor.css` uses
  `li[data-bullet]:before { content: attr(data-bullet) " "; }` to match the basic
  editor's literal prefixes.
- Preview is rendered by `CTDLMarkdownPreviewCtrl : CWebBrowserCtrl` (legacy
  IE/MSHTML/Trident `.NET` control from `Core/Shared/WebBrowserCtrl`). It uses the
  in-memory DOM (`IHTMLDocument2::write` after an `about:blank` navigation), so **no
  temporary HTML file is written to the filesystem**. The generated page includes
  `X-UA-Compatible: IE=edge`, UTF-8 markup, and CSS derived from the system window
  colours and content font: GitHub-like headings, lists, code blocks, blockquotes,
  links and bordered/striped tables (dark themes reverse colours if the system window
  background is dark).
  `ON_EVENT_REFLECT` is used (matching `CEnBrowserCtrl`) for `DocumentComplete` and
  `BeforeNavigate2`. Links are intercepted: TDL task links go to
  `WM_TDCM_SELECTTASK`; file URIs and external URLs (including `www.`) are opened
  outside the preview. Internal `#anchors` and `about:blank` are allowed.
  The control implements `IDocHostUIHandler` (attached through `ICustomDoc`) with
  `DOCHOSTUIFLAG_THEME | DOCHOSTUIFLAG_NO3DBORDER`, which removes IE's inset 3D
  border. Body line-height is calculated from the content font's `TEXTMETRIC` so
  ordinary lines match the RichEdit editor's single-line spacing.
- Preview is hidden in Plain Text mode and the RichEdit stays alive/hidden in
  Markdown mode, preserving the plain text, undo history and content APIs. Content
  refreshes on `SetContent`/`SetTextContent`/`SetContentFont`/`SetUITheme`/app prefs
  changes, task selection changes and mode switches. `SetCtrlStates`/`OnEnable` also
  update the preview's enabled state; task read-only and locked state for Simple Text
  behave as before. Spell-check and Quick Find highlighting remain editor-only.
  `ConvertToHtml` for `PLAIN_TEXT` still returns 0; HTML export semantics are
  unchanged.

### 6a. Follow-up fixes after first interactive testing (2026-12-20)

- Preview background uses `GetSysColor(COLOR_WINDOW)` (white in the normal theme) and
  `COLOR_WINDOWTEXT`, not the toolbar/theme background colour.
- Body `line-height` is computed from the content font `TEXTMETRIC`
  (`tmHeight + tmExternalLeading`) instead of `1.5`, matching the text editor's
  ordinary line spacing.
- IE's inset 3D border is removed with `IDocHostUIHandler`/
  `DOCHOSTUIFLAG_NO3DBORDER | DOCHOSTUIFLAG_THEME` (attached via `ICustomDoc`).
  The IE/MSHTML control still draws its own classic scrollbar when content
  overflows; that scrollbar is an engine limitation and does not match the modern
  RichEdit scrollbar until the preview moves to a newer engine (WebView2/GEN-004).
- Resize flicker/blank preview fixed: the pane has `WS_CLIPCHILDREN`, the preview is
  excluded from pane background erase, `LayoutComments` uses `MoveWindow(..., TRUE)`
  + `RedrawWindow(... RDW_ALLCHILDREN | RDW_UPDATENOW)` for the active preview, and
  the preview no longer invalidates the whole pane while resizing. Programmatic
  resizes leave the preview painted without mouse movement.
- Word Wrap and Show All Characters are disabled in Markdown mode (they only affect
  the hidden RichEdit editor); their handlers also ignore commands while Markdown
  mode is active. They remain enabled/checked in Plain Text mode. The frame-level
  update handlers (`CToDoListWnd`) were aligned with the pane handlers: they now check
  `!tdc.IsCommentsMarkdownPreview()` and no longer require `HasFocus(TDCSF_COMMENTS)`,
  so selecting another task while the editor is active does not disable the pane
  buttons (they remain editable-mode buttons, not focus-dependent commands).
- Pane toolbar window height is reduced by 2 px (22 px instead of 24 px) to fit the
  16 px icons with less padding.
- The preview uses raw `::ShowWindow`/`::DestroyWindow` on its HWND and MFC
  `MoveWindow` for placement; this avoids an MFC wrapper handle-detach/navigation
  quirk observed with member `ShowWindow`/raw `SetWindowPos`.

### 6b. Preview border and file-based user CSS (2026-12-20)

- Preview border now matches the text editor's thin 1px themed border: the preview
  window is created with `WS_EX_CLIENTEDGE` and `CRichEditNcBorder` (the same helper
  used by `CUrlRichEditCtrl`) replaces it with the themed edit border on
  `WM_NCPAINT`. This removes the visual mismatch with `RICHEDIT50W` while keeping
  `DOCHOSTUIFLAG_NO3DBORDER` to suppress IE's own border.
- The default stylesheet lives in the separate resources project at
  `ToDoList_Resources/Markdown-Styles/Default.css` (copied into the build output's
  `Resources/Markdown-Styles/Default.css` by the resource build script). The app's
  default path is `Resources\Markdown-Styles\Default.css`, resolved relative to the
  application folder. `Markdown-Styles/Basic.css` is also provided as the original
  simpler black/white built-in look (Arial 12 px, original generated palette/rhythm)
  for users who prefer it over the GitHub-like default; `Markdown-Styles/Editor.css`
  reproduces the original editor-matched dynamic CSS for the current editor setup
  (`Lucida Console` 10 pt -> 13 px, 13 px line-height, system window colours, original
  generated palette), and both can be selected by path in the Markdown preferences
  page.
- User CSS is selected by file path; preference `Preferences\MarkdownStyleFile`
  stores the path relative to the application folder (or an absolute path if the user
  browses elsewhere). Empty resets to the default resource path. At load time
  `CTDLMarkdownPreviewCtrl::LoadStyleFile` reads the file with
  `FileMisc::LoadFile` (BOM-aware); empty/unreadable files fall back to the built-in
  generated CSS. No CSS is stored encoded in the INI.
- The preferences page **User Interface > General > Markdown**
  (`CPreferencesMarkdownPage`, `IDD_PREFMARKDOWN_PAGE`, tree string
  `IDS_PREF_UIMARKDOWN` = "User Interface>General>Markdown") now mirrors the reminder
  sound field: `CMarkdownStylesheetEdit : CFileEdit` provides the path text box with
  embedded **Browse** and **Reload** buttons (`ID_RELOADSTYLESHEETBTN`). Browse uses a
  `.css` filter relative to the app folder; Reload re-reads the current path via
  `CTDLMarkdownPreviewCtrl::ReloadStyleFile`, updates live previews immediately, and
  reports missing/unreadable files. The separate Markdown page remains for future
  options.
- CSS loading happens in `CTDLSimpleTextContentCtrl::LoadPreferences` (the control
  wrapper called for both tasklist and app-only preference updates), so an OK/Apply in
  preferences or a Reload refreshes the visible preview without switching modes.
  `WriteHtmlToDocument` forces a repaint of the IE host after `document.write`.
  `CTDLMarkdownPreviewCtrl` tracks live preview instances for Reload.

### 6c. Tools menu reload action (2026-12-20)

- Added **Tools > Reload Markdown Style** directly below **Toggle Dark Mode**
  (`ID_TOOLS_RELOADMARKDOWNSTYLE`) to reload the configured CSS file without opening
  preferences. Its menu icon is copied from the Markdown mode icon
  (`TDCMenuIconMgr.cpp`, `AddImage(ID_TOOLS_RELOADMARKDOWNSTYLE,
  ID_COMMENTS_MODE_MARKDOWN)`), and it is always enabled.
- `CToDoListApp::OnToolsReloadMarkdownStyle` reads
  `Preferences\MarkdownStyleFile` (falling back to
  `Resources\Markdown-Styles\Default.css`) and calls
  `CTDLMarkdownPreviewCtrl::ReloadStyleFile`, updating all live previews immediately;
  missing/unreadable files show a warning message box.

### 6d. Preview zoom reset, context menu and zoom level (2026-12-21)

- The legacy WebBrowser preview's optical zoom is controlled through
  `IWebBrowser2::ExecWB`/`OLECMDID_OPTICAL_ZOOM` (`CTDLMarkdownPreviewCtrl::GetZoom`,
  `SetZoom`, `ResetZoom`, `ZoomIn`, `ZoomOut`). Zoom is clamped to 10-1000% and queried
  synchronously; commands are ignored until the about:blank document is ready and the
  initial/pending zoom (100%) is applied on `DocumentComplete`.
- Switching tasks resets the preview zoom to 100% (`CTDLCommentsCtrl::SetContent` and
  `ClearContent`), matching the plain-text RichEdit editor's reset when its content is
  replaced. Mode toggles and CSS reloads keep the current zoom.
- The preview context menu is now host-owned (`IDocHostUIHandler::ShowContextMenu`
  returns `S_OK` and uses an `IDR_MISC` submenu `MM_MARKDOWNPREVIEW`) with Copy,
  Select All, Zoom In, Zoom Out and Reset Zoom (100%); a disabled `Zoom: N%` row shows
  the current level. The reset item is disabled at 100%.

### 6e. Splitter-drag flicker fix (2026-12-21)

- `CSimpleSplitter::DoubleBufferPanes()` (PERF-002) renders panes containing a task
  view or `RICHEDIT50W` through `WM_PRINT` and blits the result over the pane during a
  drag. In Markdown mode the comments pane still contains the hidden plain-text
  RichEdit, so the pane was double-buffered; the legacy IE/MSHTML preview does not
  render through `WM_PRINT`, so the blit overwrote it with the buffer's white fill.
  Because the direct `BitBlt` bypasses invalidation, the preview stayed white until
  mouse hover invalidated parts of it (content then appeared piecemeal).
- `PaneHasRichEdit()` now ignores hidden RichEdits, and `DoubleBufferPanes()` skips any
  pane containing a visible browser/ActiveX child (`Shell Embedding`,
  `Shell DocObject View`, `Internet Explorer_Server`). The comments pane uses the normal
  paint path while the Markdown preview is visible; the task view and plain-text
  comments keep drag-time double buffering.
- Text -> Markdown mode switches no longer expose the pane/theme background: the
  preview is refreshed (Markdig conversion + `document.write`) while still hidden, then
  shown and synchronously redrawn before the RichEdit is hidden. On the first switch the
  browser must be visible to complete its initial `about:blank` navigation, so the
  preview is shown *behind* the editor until `DocumentComplete` (posted
  `WM_SIMPLETEXT_PREVIEWREADY`); only then is it brought to the front, repainted and
  the editor hidden. Pending focus moves to the preview only if the editor still had
  focus.

- Switching comments modes via the pane toolbar preserves focus: focus moves to the
  new editor/preview only when the comments pane already had focus. Previously the
  toolbar command always focused the editor/preview, stealing focus from the task
  view so keyboard task commands such as Ctrl+C/Ctrl+V stopped working (the menu still
  worked because it is not focus-dependent). On the first Markdown switch the browser
  is focused briefly (and the previous focus restored) because the IE control also
  needs focus to activate and complete its initial `about:blank` navigation; without
  it the preview stayed hidden behind the editor.

### 6f. Stylesheet selection via scanned comboboxes (2026-12-21)

- The Markdown stylesheet preference (`Preferences\MarkdownStyleFile`) is now selected from a
  combobox instead of a free-form path edit/browse/reload control. `CTDLMarkdownPreviewCtrl`
  scans `Resources\Markdown-Styles\*.css` (`GetStyleFiles`, `GetStyleFileKey`,
  `GetStyleDisplayName`) and stores the selected file relative to the application folder
  (`Resources\Markdown-Styles\<name>.css`). Legacy paths outside that folder fall back to
  `Default.css`; bare filenames are resolved against the styles folder.
- The preferences page **User Interface > General > Markdown** uses the new
  `CTDLMarkdownStyleComboBox`; its list is built only when the page is first shown (i.e. when
  the preferences dialog is opened), matching the theme combobox. The old
  `CMarkdownStylesheetEdit` browse/reload edit was removed; **Tools > Reload Markdown Style**
  remains for reloading the selected stylesheet after external edits.
- The Simple Text pane toolbar embeds the same `CTDLMarkdownStyleComboBox` after the Markdown
  mode separator. A hidden placeholder button (unique command ID) reserves the combobox
  width only while Markdown preview is active; its width and the combobox placement are
  re-applied in `LayoutComments`/`OnShowWindow` so a tasklist starting directly in Markdown
  mode lays out correctly. Using a button placeholder also avoids resizing the wrong
  separator because all separators share `ID_SEPARATOR`.
  A single separator always splits the mode buttons from their options: in Plain Text it is
  followed by **Word Wrap** and **Show All Characters**; in Markdown preview those
  editor-only items are removed from the toolbar and reinserted in Plain Text mode, so they
  vanish rather than appearing disabled, and the separator is followed by the style
  combobox. Changing the combobox writes `Preferences\MarkdownStyleFile`, saves INI
  preferences and reloads the CSS in all live previews. Other panes' combos are synchronised
  via `WM_SIMPLETEXT_STYLECHANGE`; the toolbar list is built once when the toolbar is created
  and is not rescanned on task selection.
- `CTDLMarkdownPreviewCtrl::GetCurrentStyleFile`/`SetCurrentStyleFile` track the active
  stylesheet for toolbar selection without re-reading the preference or rescanning the folder.

### 6g. Raw HTML parser toggle (2026-12-21)

- Added the per-tasklist `MarkdownRawHtml` FileState under `FileStates\<tasklist>`
  (default `1`; stored alongside `SimpleTextMode`). It controls whether Markdig parses
  raw HTML/XML in the Markdown preview.
- The Simple Text toolbar's Markdown-only section now contains the style combobox followed
  by a checked **Allow Raw HTML** button (`ID_COMMENTS_MARKDOWN_RAWHTML`, image key `230`
  appended to `app_toolbar_std.bmp`). The button is shown only in Markdown preview; Plain
  Text shows only the editor-only Word Wrap / Show All Characters buttons after the single
  separator.
- Toggling the button persists `MarkdownRawHtml` immediately and re-renders the preview.
  `MarkdownConverter.ToHtml` now receives the option, selects a Markdig pipeline built
  with or without `DisableHtml()`, and the native bridge signature passes the flag through.
  When disabled, raw HTML/XML is escaped as text by Markdig.
- Simple Text toolbar icons `225`-`230` were redrawn at full 16x16 size (crisp 1px
  borders/lines with anti-aliased curves: word wrap, pilcrow, document, eye, Markdown logo
  and raw HTML icons) to match the main toolbar's use of available icon space.

### 6h. Preview DPI scaling (2026-12-26, resolved 2026-12-27)

- The legacy MSHTML preview opts into IE8+ high-DPI layout by including
  `DOCHOSTUIFLAG_DPI_AWARE` in `CTDLMarkdownPreviewCtrl::GetHostInfo`
  (`TDLMarkdownPreviewCtrl.cpp:805`). ToDoList is system-DPI-aware
  (`res/todolist.exe.manifest`), so without the flag CSS `px` stayed at physical device
  pixels while the RichEdit editor's font scaled with the system DPI. With the flag,
  MSHTML computes document pixels at 96 DPI and Windows scales all CSS lengths (font
  sizes, `line-height`, padding, table cells) uniformly.
- Root cause of the initial failure: with `DOCHOSTUIFLAG_DPI_AWARE` active, MSHTML's
  **natural** optical zoom equals the DPI factor (`175` at 168 DPI / 175%), not `100`.
  `OLECMDID_OPTICAL_ZOOM` values are raw percentages where `100` means unscaled 96-DPI
  CSS pixels. The earlier one-time zoom toggle in `OnDocumentComplete` (calling
  `ExecOpticalZoom(99)` then `SetZoom(100)`) therefore collapsed the DPI-scaled layout
  back to 100 physical pixels. The toggle and `m_bDpiZoomRefreshed` have been removed;
  the `ICustomDoc` host handler on the `about:blank` document is sufficient.
- `GetZoom`/`ExecOpticalZoom`/`SetZoom` (`TDLMarkdownPreviewCtrl.cpp:310-380`) now
  convert between the user-facing percentage (`100` = DPI-scaled normal) and the raw
  optical value using `ZoomPercentToOptical`/`OpticalZoomToPercent`
  (`TDLMarkdownPreviewCtrl.cpp:47-56`): `MulDiv(percent, GetSystemDPI(), 96)` and the
  inverse, clamped to `10..1000` for `ExecWB` and to `OpticalZoomToPercent(1000)` for
  user zoom. `Zoom In/Out/Reset` and the context-menu zoom readout remain correct.
- `GetDefaultCss` (`TDLMarkdownPreviewCtrl.cpp:520`) converts the editor font's
  DPI-scaled `LOGFONT` height and `TEXTMETRIC` line height back to 96-DPI CSS pixels so
  the generated fallback CSS is not double-scaled when `DOCHOSTUIFLAG_DPI_AWARE` is
  active.
- Verified at 175% system scaling (168 DPI, process awareness `SYSTEM_DPI_AWARE`): with
  `GetHostInfo` flags `0x40040004` and no explicit zoom call, `ExecWB` reports natural
  zoom `175`; a raw `<div style="width:100px;height:100px">` renders `175x175` physical
  pixels (was `100x100` with the old zoom toggle), and `SetZoom(110)` renders `193x193`
  with `GetZoom() == 110`. `TDLTest` passed `310454/310454` tests and the debug run
  produced no assertion-log growth.
- Tested and ruled out: exposing `IDocHostUIHandler` through a custom MFC
  `COleControlSite` via `CTDLCommentsCtrl::CreateControlSite` (called `GetHostInfo`
  earlier but did not fix the zoom-collapsed result), creating the control with
  `WS_VISIBLE`, and document mode/`X-UA-Compatible` (MSHTML scaled in IE7/IE8 modes).
  A WinForms harness initially appeared to contradict TDL because its reflection
  `ExecWB` calls reported success without changing the rendered box; it never exercised
  the zoom semantics that broke TDL. Temporary `DpiDbg` instrumentation was removed.

### 6i. Read Mode button removed (2026-12-27)

- The unimplemented Read Mode button was removed from the Simple Text pane toolbar
  because the Markdown preview covers the read-only use case. `GetSimpleTextToolbarSpec()`
  now lists Plain Text, Markdown, separator, then the editor/preview options.
- The `ID_COMMENTS_MODE_READMODE` command ID, tooltip string, icon-strip slot (`228`) and
  `SIMPLETEXT_MODE_READMODE` enum value remain reserved so persisted `SimpleTextMode=1`
  values still clamp to Plain Text and the positional icon keys stay stable.
- Removed the Read Mode cases from `OnSimpleTextModeCmd`/`OnUpdateSimpleTextMode` and the
  toolbar check-button list.

### 6j. Markdown stylesheet combobox vertical padding (2026-12-27)

- `CTDLMarkdownStyleComboBox` is created programmatically and only receives the toolbar
  font after `Create`, so the default combobox item height left extra space above the
  text. The control now handles `WM_SETFONT` and resets the selection-field and list item
  heights from the current font using the same `COwnerdrawComboBoxBase` formula
  (`GetFontPixelSize` plus edge/fudge padding), and does the same on subclassing.

### 6k. Code-block tab width in Markdown preview (2026-12-27)

- MSHTML does not support CSS `tab-size`, so code blocks rendered tabs at the
  browser's default tab stops instead of the editor's 2-column width
  (`TDLSimpleTextContentCtrl.cpp` `TAB_WIDTH = 2`).
- `MarkdownConverter` now replaces the default Markdig `CodeBlockRenderer` with a
  `TabExpandingCodeBlockRenderer`. For fenced code blocks whose opening fence is preceded
  only by whitespace (including fences nested inside lists), it rebuilds the content lines
  from the normalized source lines: each line's tabs are expanded to spaces at 2-column
  stops and the opening fence's indentation width is removed as a baseline. This keeps
  relative indentation identical to the plain-text editor (a tab after an odd fence
  indentation expands to one space, not two) and avoids Markdig's own tab-based
  indentation stripping shifting columns. Other code blocks fall back to expanding tabs
  in Markdig's parsed `CodeBlock` line slices; non-fenced `StringLineGroup` tabs are
  expanded in place before `base.Write`.
- The source normalizer (`NormalizeSource`, formerly `NormalizeBulletPrefixes`) keeps
  tracking fenced code blocks solely to skip custom bullet-prefix rewriting inside them;
  its fence detection no longer limits indentation to 3 characters so nested list fences
  are also protected. Tabs outside code blocks are untouched.
- The earlier source-level and slice-only implementations failed for the
  `Markdown Test.tdl` / `Code Mix` task because its fences are indented by multiple
  tabs/spaces inside nested bullet items and mixed tabs/spaces produced inconsistent
  relative indentation (`firstName` was over-indented versus `class`); the fence-baseline
  source reconstruction fixes both cases.
- Root cause of the remaining visual difference: `m_toolbar.GetFont()` is the default GUI
  font (Segoe UI 9pt) because the pane toolbar does not inherit the app UI font, so the
  combobox rendered taller than every other combobox (which use the pane/frame Tahoma 8pt
  font). `InitSimpleTextToolbar` now sets the combobox font from the comments pane font
  (`GetFont()`), falling back to the toolbar font, matching the main toolbar comboboxes.

### 6l. Preview zoom scrolling and copy fixes (2026-12-27)

- Scrolling with cursor keys or the mouse wheel stopped working after zooming because
  keyboard focus could sit on the WebBrowser control's outer `Shell Embedding` window
  (the `CTDLMarkdownPreviewCtrl` HWND and `TrackPopupMenu` owner) instead of its
  `Internet Explorer_Server` child, which is the window that handles document scrolling.
  `CTDLMarkdownPreviewCtrl::FocusDocument()` (`TDLMarkdownPreviewCtrl.cpp:438`) locates
  the IE server child and focuses it; `OnSetFocus` (`:698`) forwards focus from the
  wrapper, and `ShowContextMenu` (`:852`) restores focus after the popup menu closes.
  This also covers `m_preview.SetFocus()` calls from mode switches and pane activation.
- Ctrl+C and Ctrl+A in the preview were swallowed by the hidden RichEdit editor:
  `CTDLCommentsCtrl::ProcessMessage` forwarded every key to `m_ctrlComments`, whose
  `CTDLSimpleTextContentCtrl::ProcessMessage` handled Ctrl+C/Ctrl+A by copying/selecting
  in the hidden control. `CTDLCommentsCtrl::ProcessMessage`
  (`TDLCommentsCtrl.cpp:970`) now detects an active, focused preview, routes Ctrl+C and
  Ctrl+A through `CTDLMarkdownPreviewCtrl::CopySelection()`/`SelectAll()`
  (`ExecWB(OLECMDID_COPY/SELECTALL)`, matching the context-menu commands), and returns
  `FALSE` for other keys so the browser handles them. The context menu itself already
  used the same `ExecWB` commands.
- Verified with a Debug build and `TDLTest` (`310454/310454` tests succeeded). Temporary
  probes used an isolated temp INI/tasklist and did not modify the user's tasklists.

### 6m. Markdown preview dark-mode colour override (2026-12-27)

- The file-based stylesheets (`Resources\Markdown-Styles\Default.css` and the other
  shipped styles) hard-code light colours and were used verbatim by
  `CTDLMarkdownPreviewCtrl::BuildCss()`, so the preview stayed light in TDL dark mode.
  The generated fallback `GetDefaultCss()` remained dark-aware (it derives colours from
  `GetSysColor(COLOR_WINDOW/COLOR_WINDOWTEXT)` and `IsDarkColour`) but is bypassed
  whenever a stylesheet loads, which is the normal case because
  `CTDLSimpleTextContentCtrl::LoadPreferences` falls back to `Default.css`.
- `BuildCss()` now appends a dark override block after the user stylesheet when
  `CDarkMode::IsEnabled()` and the new preference `Preferences\MarkdownDarkModeOverride`
  (default `1`) is enabled. The override reuses the generated-CSS palette
  (`GetMarkdownCssColours()`: base window/text, muted text, borders, code background,
  link colour, alternate table rows) and overrides `html, body` background/text,
  muted headings, links, borders (`h2`, `hr`), blockquotes, `code`/`pre`, table borders
  and striping, and `kbd`, using `!important` so it wins over the loaded stylesheet.
  `pre code` keeps a transparent background to avoid double code blocks.
- The Markdown preferences page (`User Interface > General > Markdown`) gained the
  checkbox **Override stylesheet colours in Dark Mode**
  (`IDC_MARKDOWNDARKOVERRIDE`) with an explanatory note. `CPreferencesMarkdownPage`
  loads/saves `MarkdownDarkModeOverride`; `CTDLSimpleTextContentCtrl::LoadPreferences`
  applies it via `CTDLMarkdownPreviewCtrl::SetDarkModeOverride`. Because app-only
  preference updates call `RefreshPreview()` after `LoadPreferences`, toggling the
  option refreshes the visible preview without switching modes. Users whose stylesheet
  already supplies dark colours can turn the override off.
- Dark mode still requires a restart (`Tools > Toggle Dark Mode`), so the override is
  rebuilt when the preview document is written after startup.

### 6n. Dark mode dropdown hover colour (2027-01-02)

- `CTDLMarkdownStyleComboBox` derived from plain `CComboBox` and was not owner-drawn, so
  the Windows dark app-mode listbox drew the hovered dropdown item with a light/white
  highlight while TDL's `WM_CTLCOLORLISTBOX` hook kept the text white. It now derives from
  `COwnerdrawComboBoxBase`, using the shared `GetItemColors` highlight/text colours
  (`COLOR_HIGHLIGHT` → `DM_HIGHLIGHT` blue in dark mode), matching all other comboboxes.
  `IDC_MARKDOWNCSS` in `ToDoList.rc` gained `CBS_OWNERDRAWFIXED` for the preferences page
  subclass; the duplicated `OnSetFont`/item-height code was replaced by the base class.

### 6o. Consistent first-line top spacing (2027-01-02)

- A list with a blank line between items is parsed by Markdig as a *loose* list, so
  each item's content is wrapped in `<p>`; a list without blank lines is *tight* and has
  no `<p>` wrappers. Stylesheets apply top/inter-item spacing via `li > p`
  (`Plain.css:49`, generated CSS `TDLMarkdownPreviewCtrl.cpp:721`), so `Task 2`
  (`- Item 1\n- Item 2`) had no top margin while `Task 2.1`
  (`- Item 1\n\n- Item 2`) did.
- The first-line spacing is defined in the stylesheets themselves (replacing the old
  `body > *:first-child { margin-top: 0 !important; }` reset) and in the generated
  fallback CSS (`GetDefaultCss`), not appended by `BuildCss`, so custom stylesheets keep
  full control. Rules: non-heading first blocks get `margin-top: 1em`, a leading
  `h1`-`h6` gets `margin-top: 0`, and the first nested blocks of the first body block get
  `margin-top: 0` (avoids double spacing for a loose first list).

### 6p. Copy generated preview HTML (2027-01-02)

- Added **Copy HTML** (`ID_COMMENTS_COPYHTML`, `resource.h:34176`) to the preview context
  menu (`IDR_MISC` submenu `MM_MARKDOWNPREVIEW` in `ToDoList.rc`). It copies the complete
  generated HTML document (including the inline `<style>` block and the Markdig body
  fragment) that was last written to the view via `document.write`.
- `CTDLMarkdownPreviewCtrl::WriteHtmlToDocument()` now caches the generated document in
  `m_sHtml` (`TDLMarkdownPreviewCtrl.cpp`), and `CopyHtml()` puts it on the clipboard with
  `Misc::CopyTexttoClipboard` (`TDLMarkdownPreviewCtrl.cpp`). The menu command is handled
  in `ShowContextMenu` alongside Copy/Select All/Zoom.

### 6q. Task shortcuts while Markdown preview has focus (2027-01-02)

- Copying/cutting/deleting a task (Ctrl+C/Ctrl+X/Delete) stopped working once the
  Markdown preview was opened and had focus, while pasting (Ctrl+V) still worked.
  `CToDoListWnd::SendShortcutCommand` requires `TDCSF_TASKVIEW` focus for
  `ID_EDIT_CUT`, `ID_EDIT_COPY`, `ID_EDIT_SELECT_ALL`, `ID_EDIT_PASTE`,
  `ID_DELETEALLTASKS` and `ID_DELETETASK`, so focus in the read-only preview blocked
  them. Ctrl+V worked only because the default shortcut maps to `ID_EDIT_PASTEAFTER`,
  which was not focus-gated. In addition, `CTDLCommentsCtrl::ProcessMessage` consumed
  Ctrl+C in the preview unconditionally (even with no document selection), so the task
  copy shortcut never reached `SendShortcutCommand`.
- `SendShortcutCommand` now treats focus in the active Markdown preview
  (`IsCommentsMarkdownPreview() && HasFocus(TDCSF_COMMENTS)`) like task-view focus for
  those task commands. `CTDLMarkdownPreviewCtrl::HasSelection()` checks the MSHTML
  selection type; `CTDLCommentsCtrl::ProcessMessage` only routes Ctrl+C to
  `CopySelection()` when the preview actually has a selection, otherwise it falls
  through to the task copy shortcut. Ctrl+A still selects all preview text.
- Focus preservation from 6e is reinforced: `CTDLCommentsCtrl` remembers the previous
  focus across the asynchronous preview-ready transition and
  `RestoreFocusIfPreviewStole()` restores it if showing the browser moves focus into
  the preview when the comments pane did not have focus. This keeps opening the preview
  from the toolbar from stealing task-view focus again.
- Selecting another task while the preview was already active (and startup with
  Markdown mode persisted) still moved focus from the task tree to the
  `Internet Explorer_Server` child because MSHTML's `document.write`/`close` in
  `CTDLMarkdownPreviewCtrl::WriteHtmlToDocument()` re-activated the browser.
  `WriteHtmlToDocument()` and `ExecOpticalZoom()` now capture the focused window
  before operating and restore it only when focus moved into the preview and was
  not already inside the preview. While the browser operation is in progress they
  notify the previous focus window's parent via
  `WM_TDCM_PRESERVESELECTIONFOCUS`, which makes the task view keep using the
  focused selection colour for that transient focus loss instead of repainting the
  inactive colour (no blue/light-blue/blue flicker and no full-list redraw).
  `RestoreFocusIfPreviewStole()` likewise leaves focus alone if the previous focus
  was already inside the preview, so an actively used preview is never pulled back
  to the task view.
- Task selection in the tree and the adjacent columns table are painted
  independently. `CTreeListSelectionHelper::SyncListSelection()` force-updated the
  tree but only force-updated the list for multi-selection. Because the Markdown
  preview renders synchronously inside the selection-change notification, the
  table's queued paint waited until preview rendering finished. The list is now
  updated immediately for single selection too, so both panes highlight together.

### 7. Phased plan status

| Phase | Status | Notes |
|---|---|---|
| 1. Mode model + pane toolbar + per-tasklist pref + icon/tooltip plumbing | Done | Read Mode button present but disabled; Word Wrap/Show All Characters moved from main toolbar |
| 2. Markdig helper with NuGet `PackageReference`, bridge, custom bullet prefixes | Done | Pinned Markdig 0.18.3; custom prefix normaliser; native bridge verified |
| 3. IE/MSHTML preview control, theme/font CSS, sync, links | Done | In-memory DOM write; no temp file; link interception |
| 4. Read Mode implementation | Deferred | Disabled button, command ID reserved; needs definition/research |
| 5. Syntax highlighting in plain text | Out of scope | RichEdit feasibility noted above |

### 8. Remaining risks

- The existing Markdown plugin and this helper share `Markdig.dll` by name in the app
  folder; keep versions aligned (currently 0.18.3) until version isolation/upgrade is
  planned.
- NuGet restore is required before building from a clean tree (root scripts now pass
  `/restore`); offline builds need a populated package cache.
- Legacy IE/MSHTML CSS/DOM limits remain (no modern CSS/JS); raw HTML is allowed per
  decision, so untrusted Markdown content can contain active content/scripts. Link
  navigation is intercepted and browser dialogs are silent, but sanitization is a
  future hardening task.
- Preview rendering is synchronous on updates; large comments could cause noticeable
  cost when converting/writing the DOM. Consider debouncing/size limits later.
- Quick Find highlighting in preview, Markdown editing, preview print/copy interactions
  and WebView2 replacement remain future work (GEN-004).
- Pane toolbar layout at very narrow widths/high DPI and theme recreation should be
  rechecked when UI-006 phase 4 moves the format combo above the editor.

### 9. Remaining open questions

- Exact Read Mode semantics (beyond read-only/display variation) and whether its
  button should stay disabled or be hidden until defined.
- Which additional Markdig options/extension set should be exposed as user
  preferences, and whether/when raw HTML should be sanitized.
- Should Markdown mode ever become editable instead of preview-only?
- Preview equivalents for Quick Find highlighting/spell-check later?
- Should HTML export of `PLAIN_TEXT` optionally reuse Markdown conversion? (Keep
  `ConvertToHtml` returning 0 unless explicitly opt-in.)
- Revisit WebView2 per GEN-004 (without changing toolbar/storage design).

### 10. Comparison with the original Markdown Content Plugin

The existing `Plugins/ContentControl/MDContentControl` plugin is not required for the
new Simple Text Markdown mode, but it still has capabilities the built-in solution
does not provide. The split view is not selectable between vertical and horizontal; it
auto-orients based on the available aspect ratio (`MDContentControlForm.cs:700-713`)
and remembers the split position and word wrap (`MDContentControlCore.cs:113-134`).

| Capability | Plugin | Built-in TED-006 solution |
|---|---|---|
| Content format | Markdown is a real per-task content format (`MARKDOWN_GUID`, UTF-16 custom comments) so plain-text and Markdown tasks can coexist; existing Markdown-format tasks stay editable (`MDContentControlBridge.cpp:60-72`, `MDContentControlCore.cs:55-76`) | Markdown is a per-tasklist display mode over `PLAIN_TEXT`; all tasks in a tasklist share the mode |
| HTML export / Copy as HTML / print | `IContent::ConvertToHtml` converts Markdig output, resolves relative image paths and copies images into the export image folder (`MDContentControlForm.cs:112-185`, `MDContentControlCore.cs:197-210`, `MDContentControlBridge.cpp:100-130`) | `CTDCSimpleTextContent::ConvertToHtml` still returns `0`; preview is display-only and HTML export treats plain text as text |
| Text content API | `GetTextContent` returns rendered preview text (`PreviewBrowser.Document.Body.InnerText`), so comments columns, tooltips and text-based consumers omit Markdown markup (`MDContentControlForm.cs:213-218`, `MDContentControlCore.cs:67-75`) | `GetTextContent` returns the raw Markdown source text |
| Rich paste/drop | HTML -> Markdown via ReverseMarkdown, RTF -> HTML -> Markdown, file drops become `[name](url)` / `![name](url)` links, optional source URL appended to pasted HTML (`MDContentControlForm.cs:52-75`, `:292-420`, project references `MDContentControlCore.csproj:96-101`) | Plain-text paste/drop only; no RTF/HTML-to-Markdown conversion |
| Live editing + preview | Split editor/preview updates while typing, auto vertical/horizontal orientation, saved split position and word wrap (`MDContentControlForm.cs:427-445`, `:536-574`, `:700-713`) | Toggle between full-pane plain-text editor and read-only preview; split view intentionally not available |
| Link tooltips | Parent host supplies link tooltips (`MDContentControlForm.cs:32`, `MDContentControlCore.cs:39-48`) | Links are intercepted for navigation, but no host link tooltips yet |
| Existing tasklist compatibility | Tasks already stored in the plugin's Markdown format remain usable | Removing the plugin would require a migration or keeping the plugin available for old tasks |

Built-in advantages over the plugin: default for every task, per-tasklist mode, user
selectable CSS file with reload, custom TDL bullet prefixes, soft line breaks, task
link interception, no temp HTML file, and no content-plugin dependency
(`Core/ToDoList/TDLMarkdownPreviewCtrl.cpp`, `Core/Markdown/TDLMarkdown/MarkdownConverter.cs`,
`Core/ToDoList/TDLSimpleTextContentCtrl.cpp`, `Core/ToDoList/TDLCommentsCtrl.cpp`).

Recommendation: keep the plugin for now if existing tasklists contain tasks saved in
its Markdown format, or if Markdown in HTML export/print, rich HTML/RTF paste
conversion, rendered-text `GetTextContent`, or live split editing are still needed.
If it is retired later, port HTML export/Copy-as-HTML (opt-in for `PLAIN_TEXT` so
existing plain-text export is unchanged), relative image/base-path resolution and
optionally rich paste/drop; the split view is intentionally left behind.

### 11. Verification (2026-12-20)

- `MSBuild.exe Core\ToDoList_Core.sln /restore /t:Build
  /p:Configuration="Unicode Debug" /p:Platform=Win32 /m` succeeds; same for
  `Unicode Release`. Helper DLLs (`TDLMarkdownBridge.dll`, `TDLMarkdown.dll`,
  `Markdig.dll`) are copied to `Core/ToDoList/Unicode_Debug|Unicode_Release` and
  `Plugins/debug|release`.
- `TDLTest.exe` ran as part of Debug build: **310449/310449 tests succeeded**
  (including all 139 `CTDLSimpleTextContentCtrlTest` tests).
- Native bridge probe (32-bit test exe loading `TDLMarkdownBridge.dll` from the app
  folder) produced expected HTML from Markdig: heading, custom-prefix items rendered
  as list items, nested custom item, pipe table, raw HTML and untouched fenced code
  block.
- Interactive smoke test with an isolated temp INI (`-i`) and copy of a test tasklist
  (`tdl_test.tdl`) containing Markdown comments:
  - pane toolbar appears only in the task view with 6 controls and correct spacing;
    Markdown check state highlights after switching; Read Mode is disabled;
  - Word Wrap and Show All Characters toggles work from the pane toolbar in Plain
    Text mode and change the editor state (`WM_GETWORDWRAP` 1 -> 0,
    `WM_GETSHOWALLCHARS` 0 -> 1);
  - switching Plain Text <-> Markdown switches visibility of `RICHEDIT50W` and
    `Shell Embedding` in the same content rectangle and keeps a single preview
    control; preview renders heading, custom bullet items and table; no new
    assertions from comments/Markdown/toolbar/preview code;
  - graceful close saves `SimpleTextMode=2` under `[FileStates\tdl_test.tdl]` and
    Word Wrap/Show All Characters under `[FileStates\tdl_test.tdl\PLAIN_TEXT]`;
  - startup/reload reads `SimpleTextMode` and opens in Markdown preview.
  (Debug runs also show pre-existing `DialogHelper.cpp(1392)` assertions from the
  hidden reminder dialog; unrelated to these changes.)
- Interactive smoke test after the feedback fixes: white preview background, tighter
  editor-matched line spacing, no inset 3D border, 22 px pane toolbar, toolbar height
  and spacing correct; after repeated programmatic main-window resizes the preview
  remains correctly positioned below the toolbar and fully painted without mouse
  movement; Word Wrap/Show All Characters appear disabled in Markdown mode. The IE
  content scrollbar remains the classic IE scrollbar (engine limitation).
- Interactive smoke test after the border/CSS-file changes:
  - Preferences -> User Interface > General > Markdown opens the new page showing
    the default path `Resources\Markdown-Styles\Default.css` in a text field with
    embedded Browse and Reload buttons;
  - editing the path to a custom `.css` file and clicking OK writes
    `MarkdownStyleFile` under `[Preferences]` and immediately re-renders the visible
    preview (verified peach background / red heading without mode switching);
  - relaunching with the saved path loads the custom stylesheet at startup;
  - preview left/top border pixels now match the editor's 1px themed border colour
    (`ABADB3`) instead of the previous 2px classic 3D edge;
  - Tools > Reload Markdown Style is present below Toggle Dark Mode with the Markdown
    menu icon;
  - Debug and Release solution builds succeed with the new page/project entries.
- Not verified interactively yet: actual mouse-clicking external/task links in the
  preview (handlers are wired via `ON_EVENT_REFLECT` and mirror `TDLBrowserDlg`),
  dark-theme visual pass, very large comments, and non-`PLAIN_TEXT` task formats in
  the UI (code paths hide toolbar/preview via `IsSimpleTextContent()`).
