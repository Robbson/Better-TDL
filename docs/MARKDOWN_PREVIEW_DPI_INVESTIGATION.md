# Markdown Preview DPI Scaling Investigation

**Status:** In progress — blocked on why `DOCHOSTUIFLAG_DPI_AWARE` is ignored in the ToDoList host
**Date:** 2026-12-26
**Related:** [customized/text-editor/TED-006-simpletext-modes-and-markdown-preview.md](../customized/text-editor/TED-006-simpletext-modes-and-markdown-preview.md) §6h

## Goal

Make the MSHTML-based Markdown preview content scale with the Windows DPI setting like the
RichEdit/simple-text comments editor, without replacing the MSHTML renderer.

## Current implementation (not yet working)

- `Core/ToDoList/TDLMarkdownPreviewCtrl.cpp`
  - `GetHostInfo()` sets `DOCHOSTUIFLAG_THEME | DOCHOSTUIFLAG_NO3DBORDER | DOCHOSTUIFLAG_DPI_AWARE`
    (`flags = 0x40040004`).
  - `SetZoom()` was refactored to use a new `ExecOpticalZoom()` helper.
  - `OnDocumentComplete()` performs a one-time optical-zoom toggle (`99` then negotiated zoom)
    intended to force MSHTML to re-read the DPI flag after `ICustomDoc::SetUIHandler`.
  - `GetDefaultCss()` converts the DPI-scaled `LOGFONT` height and `GetTextMetrics` line height
    back to 96-DPI CSS pixels (`MulDiv(value, 96, GetSystemDPI())`) to avoid double scaling.
- `Core/ToDoList/TDLMarkdownPreviewCtrl.h`
  - Added `m_bDpiZoomRefreshed` and `ExecOpticalZoom()`.
- **Temporary debug instrumentation currently present** (must be removed before finalizing):
  - Static `DpiDbg(...)` helper and calls in `Create`, `ExecOpticalZoom`, `WriteHtmlToDocument`,
    `OnDocumentComplete`, `ApplyHostUIHandler`, `GetHostInfo`.
  - Writes to `%TEMP%\tdl_preview_dpi.log`.

Unrelated changes in the working tree that should be kept separate:
- `AGENTS.md` — updated host-matched MSBuild/toolchain guidance (GEN-017).
- `.gitignore` — pre-existing user modification.

## Verified environment / evidence

- This machine is ARM64 Windows with **175% display scaling**:
  - `HKCU\Control Panel\Desktop\WindowMetrics\AppliedDPI = 168`
  - DPI-aware test process reports `GetDpiForSystem() = 168`, `LOGPIXELSX = 168`.
- TDL debug build logs `Create ... dpi=168 scale=1.75`.
- Running `C:\Tools\Better TDL\ToDoList.exe` reports
  `GetProcessDpiAwareness = 1` (`SYSTEM_DPI_AWARE`). Its manifest has
  `<dpiAware>True</dpiAware>`; the runtime call
  `SetProcessDpiAwarenessContext(PER_MONITOR_AWARE)` in `ToDoList.cpp:503` likely fails once
  manifest awareness is set (confirmed with the test harness returning `False`).
- Synthetic tasklist used for measurement: one task with Markdown raw HTML
  `<div style="width:100px;height:100px;background:#ff0000;font-size:20px">DPI</div>`.
  The preview renders the box at **100x100 physical pixels** (glyph component 7x12), i.e.
  **unscaled**. Screenshot: `C:\Users\robbs\AppData\Local\Temp\kilo\tdl_preview_test2\preview_debug2.png`.
  Same result when switching to Markdown mode at runtime (`preview_runtime_switch2.png`).
- Instrumentation log from the debug app (`%TEMP%\tdl_preview_dpi.log`):
  ```
  Create this=1216C718 dpi=168 scale=1.75
  OnDocumentComplete pendingFrag=1 pendingZoom=100 refreshed=0
  SetUIHandler hr=00000000
  WriteHtml len=2316 customCss=2006
  GetHostInfo this=1216C718 cbSize=20 flags=40040004
  WriteHtml hr=00000000
  SetUIHandler hr=00000000
  ExecOpticalZoom 99 ok m_nZoom=100
  ExecOpticalZoom 100 ok m_nZoom=100
  ```
  So the handler is installed, `GetHostInfo` is called with the DPI flag, and write/close and
  optical zoom calls report success — yet layout stays at 100 CSS px = 100 physical px.
- **Standalone WinForms WebBrowser harness at the same system DPI works**:
  - `C:\Users\robbs\AppData\Local\Temp\kilo\dpi_mshtml_test\` (`Program.cs`, `app.manifest`,
    `DpiMshtmlTest.exe`)
  - Same handler/flags, same `about:blank` + `ICustomDoc::SetUIHandler` + write/close timing
    (`GetHostInfo` also called during `write`).
  - Tested with WinForms `HtmlDocument.Write` and direct `mshtml.IHTMLDocument2.write`,
    single/double `SetUIHandler`, IE=edge and IE=7 compatibility modes: the 100 CSS px red box
    becomes **175x175 physical pixels** when `DOCHOSTUIFLAG_DPI_AWARE` is set, and 100x100 without.
  - Conclusion: the flag itself works on this OS/DPI; the failure is specific to TDL/MFC hosting
    or another process/control state, not CSS/HTML/write method/flag value.

## Hypothesis / what remains unknown

The WinForms harness and TDL differ mainly in host creation:
- TDL uses MFC `CWebBrowserCtrl` (`CWnd::CreateControl(CLSID_WebBrowser, ...)` with
  `AfxEnableControlContainer`, `WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN`, no `WS_VISIBLE`)
  and attaches `IDocHostUIHandler` only via `ICustomDoc::SetUIHandler` on the loaded
  `about:blank` document.
- The WinForms `WebBrowser` has a different ActiveX site/container implementation.

Unverified candidates:
1. MFC `COleControlSite` / control creation path causes MSHTML to initialize DPI mode before
   `ICustomDoc::SetUIHandler` and ignores the later flag (despite calling `GetHostInfo`).
2. `ExecWB(OLECMDID_OPTICAL_ZOOM)` is not actually changing TDL layout (harness reflection zoom
   also did not change box size), so the current toggle workaround may be a no-op; test real
   zoom effect in TDL and try `IOleCommandTarget::Exec` on the document instead.
3. Visibility/activation timing in TDL (control is initially created without `WS_VISIBLE` and
   shown behind the editor before navigation; runtime mode switch also failed).
4. Attaching `IDocHostUIHandler` through the control's client site (`IOleObject::SetClientSite` /
   MFC site override) before initial navigation so `GetHostInfo` is queried at document creation.

## Suggested next steps

1. Build a minimal **MFC** harness using the repo's `CWebBrowserCtrl` /
   `CWnd::CreateControl(CLSID_WebBrowser, ...)` with the same `IDocHostUIHandler`/`ICustomDoc`
   logic and the red-box HTML. This will confirm whether MFC hosting is the trigger.
2. In that harness/TDL, test fixes in order:
   - Expose `IDocHostUIHandler` on the actual client site before navigation (or attach the
     handler before the initial `about:blank` navigation) so MSHTML sees `DPI_AWARE` from the
     start.
   - Test real optical zoom in TDL (`SetZoom(150)` / clicking zoom) and try
     `IOleCommandTarget::Exec` two-value toggle on `IHTMLDocument2` as documented by Microsoft.
   - Try navigating to an actual HTML document/file or reloading via another load path after
     setting the handler instead of only `document.write` into `about:blank`.
   - Fallback if MSHTML remains uncooperative in MFC: CSS-only compensation — multiply all CSS
     pixel lengths by `GraphicsMisc::GetDPIScaleFactor()` (custom stylesheets hard-code px for
     `font-size`/`line-height`/padding/table/kbd; most margins are already `em`), or test CSS
     `zoom` on `html`/`body` while accounting for user zoom.
3. Verify with the synthetic red-box tasklist (expect 175x175 px at 175% scaling) and compare
   preview text size against the comments editor.
4. Remove `DpiDbg` instrumentation / `DpiDbg` writes, update TED-006 §6h to match final behavior,
   and run `TDLTest`.

## Useful commands / artifacts

- Native ARM64 build (used successfully):
  ```powershell
  & "D:\Dev Tools\Microsoft\VisualStudio\MSBuild\Current\Bin\arm64\MSBuild.exe" `
    "Core\ToDoList_Core.sln" /t:Build /p:Configuration="Unicode Debug" /p:Platform=Win32 `
    /p:PreferredToolArchitecture=arm64 /m /v:minimal '/clp:ErrorsOnly;Summary'
  ```
- Harness source/test files: `C:\Users\robbs\AppData\Local\Temp\kilo\dpi_mshtml_test\`
- Synthetic tasklist + INIs/screenshots:
  `C:\Users\robbs\AppData\Local\Temp\kilo\tdl_preview_test2\`
  - `Projects.tdl`, `test.ini` (Markdown mode), `test_plain.ini` (plain mode)
  - `preview_debug2.png`, `preview_runtime_switch2.png`
- Instrumentation log: `%TEMP%\tdl_preview_dpi.log`
- Measurement note: capture the TDL window only when it is foreground or use `PrintWindow`;
  an obscured window produces screenshots of whatever covers it.
