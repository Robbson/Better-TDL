// TDLMarkdownPreviewCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "TDLMarkdownPreviewCtrl.h"
#include "TDCMsg.h"
#include "TDCEnum.h"
#include "ToDoItem.h"
#include "resource.h"

#include "..\Shared\DarkMode.h"
#include "..\Shared\EnMenu.h"
#include "..\Shared\FileMisc.h"
#include "..\Shared\GraphicsMisc.h"
#include "..\Shared\Misc.h"
#include "..\Shared\WebMisc.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////

static BOOL IsDarkColour(COLORREF cr)
{
	const int nLuminance = ((GetRValue(cr) * 299) + (GetGValue(cr) * 587) + (GetBValue(cr) * 114)) / 1000;
	return (nLuminance < 128);
}

class CPreviewFocusPreserver
{
public:
	explicit CPreviewFocusPreserver(HWND hwndPreview)
		: m_hwndPreview(hwndPreview), m_hwndPrevFocus(NULL), m_hwndView(NULL)
	{
		m_hwndPrevFocus = ::GetFocus();

		if (!m_hwndPrevFocus || (m_hwndPrevFocus == m_hwndPreview) ||
			::IsChild(m_hwndPreview, m_hwndPrevFocus))
		{
			m_hwndPrevFocus = NULL;
			return;
		}

		m_hwndView = ::GetParent(m_hwndPrevFocus);

		if (m_hwndView)
			::SendMessage(m_hwndView, WM_TDCM_PRESERVESELECTIONFOCUS, TRUE, 0);
	}

	~CPreviewFocusPreserver()
	{
		if (m_hwndView && ::IsWindow(m_hwndView))
			::SendMessage(m_hwndView, WM_TDCM_PRESERVESELECTIONFOCUS, FALSE, 0);

		if (m_hwndPrevFocus && ::IsWindow(m_hwndPrevFocus))
		{
			const HWND hwndFocus = ::GetFocus();

			if (hwndFocus && ((hwndFocus == m_hwndPreview) || ::IsChild(m_hwndPreview, hwndFocus)))
				::SetFocus(m_hwndPrevFocus);
		}
	}

private:
	HWND m_hwndPreview;
	HWND m_hwndPrevFocus;
	HWND m_hwndView;
};

static CString FormatColour(COLORREF cr)
{
	CString sColour;
	sColour.Format(_T("#%02x%02x%02x"), GetRValue(cr), GetGValue(cr), GetBValue(cr));
	return sColour;
}

static COLORREF BlendColour(COLORREF crFore, COLORREF crBack, int nPercentFore)
{
	const int nPercentBack = (100 - nPercentFore);

	return RGB((GetRValue(crFore) * nPercentFore + GetRValue(crBack) * nPercentBack) / 100,
			   (GetGValue(crFore) * nPercentFore + GetGValue(crBack) * nPercentBack) / 100,
			   (GetBValue(crFore) * nPercentFore + GetBValue(crBack) * nPercentBack) / 100);
}

static int ZoomPercentToOptical(int nPercent)
{
	const int nDPI = max(1, GraphicsMisc::GetSystemDPI());
	return max(10, min(1000, MulDiv(nPercent, nDPI, 96)));
}

static int OpticalZoomToPercent(int nOptical)
{
	const int nDPI = max(1, GraphicsMisc::GetSystemDPI());
	return MulDiv(nOptical, 96, nDPI);
}

static CString s_sCustomCss;
static CString s_sCurrentStyleFile;
static BOOL s_bDarkModeOverride = TRUE;
static COLORREF s_crCustomBack = CLR_NONE;
static COLORREF s_crCustomText = CLR_NONE;

struct MDCSSCOLOURS
{
	COLORREF crBack;
	COLORREF crText;
	COLORREF crMuted;
	COLORREF crBorder;
	COLORREF crCodeBack;
	COLORREF crLink;
	COLORREF crTableAlt;
};

static MDCSSCOLOURS GetMarkdownCssColours()
{
	MDCSSCOLOURS cols;

	if (s_crCustomBack != CLR_NONE)
	{
		cols.crBack = s_crCustomBack;
		cols.crText = ((s_crCustomText != CLR_NONE) ? s_crCustomText : GraphicsMisc::GetBestTextColor(cols.crBack));
	}
	else
	{
		cols.crBack = GetSysColor(COLOR_WINDOW);
		cols.crText = ((s_crCustomText != CLR_NONE) ? s_crCustomText : GetSysColor(COLOR_WINDOWTEXT));
	}

	const BOOL bDark = IsDarkColour(cols.crBack);

	cols.crMuted = BlendColour(cols.crText, cols.crBack, 65);
	cols.crBorder = BlendColour(cols.crText, cols.crBack, bDark ? 22 : 14);
	cols.crCodeBack = BlendColour(cols.crText, cols.crBack, bDark ? 8 : 5);
	cols.crLink = (bDark ? RGB(88, 166, 255) : RGB(9, 105, 218));
	cols.crTableAlt = BlendColour(cols.crText, cols.crBack, 3);

	return cols;
}

static CString GetDarkOverrideCss()
{
	const MDCSSCOLOURS cols = GetMarkdownCssColours();

	if (!IsDarkColour(cols.crBack))
		return _T("");

	const CString sBack(FormatColour(cols.crBack));
	const CString sText(FormatColour(cols.crText));
	const CString sMuted(FormatColour(cols.crMuted));
	const CString sBorder(FormatColour(cols.crBorder));
	const CString sCodeBack(FormatColour(cols.crCodeBack));
	const CString sLink(FormatColour(cols.crLink));
	const CString sTableAlt(FormatColour(cols.crTableAlt));

	CString sCss;
	sCss.Format(_T(
		"html, body { background: %s !important; color: %s !important; }\n"
		"h5, h6 { color: %s !important; }\n"
		"h2, hr { border-color: %s !important; }\n"
		"a { color: %s !important; }\n"
		"blockquote { color: %s !important; border-left-color: %s !important; }\n"
		"code, pre { background-color: %s !important; color: %s !important; }\n"
		"pre code { background-color: transparent !important; }\n"
		"table th, table td { border-color: %s !important; }\n"
		"table th { background-color: %s !important; }\n"
		"table tr:nth-child(2n) { background-color: %s !important; }\n"
		"kbd { border-color: %s !important; background-color: %s !important; color: %s !important; }\n"),
		(LPCTSTR)sBack,
		(LPCTSTR)sText,
		(LPCTSTR)sMuted,
		(LPCTSTR)sBorder,
		(LPCTSTR)sLink,
		(LPCTSTR)sMuted,
		(LPCTSTR)sBorder,
		(LPCTSTR)sCodeBack,
		(LPCTSTR)sText,
		(LPCTSTR)sBorder,
		(LPCTSTR)sTableAlt,
		(LPCTSTR)sTableAlt,
		(LPCTSTR)sBorder,
		(LPCTSTR)sCodeBack,
		(LPCTSTR)sText);

	return sCss;
}

static HWND FindIeServerWindow(HWND hwnd)
{
	HWND hChild = ::GetWindow(hwnd, GW_CHILD);

	while (hChild)
	{
		TCHAR szClass[64] = { 0 };

		if (::GetClassName(hChild, szClass, _countof(szClass)) &&
			(lstrcmp(szClass, _T("Internet Explorer_Server")) == 0))
		{
			return hChild;
		}

		HWND hFound = FindIeServerWindow(hChild);

		if (hFound)
			return hFound;

		hChild = ::GetWindow(hChild, GW_HWNDNEXT);
	}

	return NULL;
}

/////////////////////////////////////////////////////////////////////////////
// CTDLMarkdownPreviewCtrl

static CList<CTDLMarkdownPreviewCtrl*, CTDLMarkdownPreviewCtrl*>& GetLivePreviews()
{
	static CList<CTDLMarkdownPreviewCtrl*, CTDLMarkdownPreviewCtrl*> s_list;
	return s_list;
}

IMPLEMENT_DYNAMIC(CTDLMarkdownPreviewCtrl, CWebBrowserCtrl)

CTDLMarkdownPreviewCtrl::CTDLMarkdownPreviewCtrl()
	:
	m_nLineHeight(0),
	m_bHasFont(FALSE),
	m_bDocReady(FALSE),
	m_bNavigatingBlank(FALSE),
	m_bHasPendingFragment(FALSE),
	m_nZoom(DEFAULT_ZOOM),
	m_nPendingZoom(DEFAULT_ZOOM)
{
	ZeroMemory(&m_lfFont, sizeof(m_lfFont));
	GetLivePreviews().AddTail(this);
}

CTDLMarkdownPreviewCtrl::~CTDLMarkdownPreviewCtrl()
{
	POSITION pos = GetLivePreviews().Find(this);

	if (pos)
		GetLivePreviews().RemoveAt(pos);
}

BEGIN_MESSAGE_MAP(CTDLMarkdownPreviewCtrl, CWebBrowserCtrl)
	ON_WM_DESTROY()
	ON_WM_SETFOCUS()
END_MESSAGE_MAP()

BEGIN_EVENTSINK_MAP(CTDLMarkdownPreviewCtrl, CWebBrowserCtrl)
	ON_EVENT_REFLECT(CTDLMarkdownPreviewCtrl, 250 /*DISPID_BEFORENAVIGATE2*/, BeforeNavigate2, VTS_DISPATCH VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PVARIANT VTS_PBOOL)
	ON_EVENT_REFLECT(CTDLMarkdownPreviewCtrl, 259 /*DISPID_DOCUMENTCOMPLETE*/, OnDocumentComplete, VTS_DISPATCH VTS_PVARIANT)
END_EVENTSINK_MAP()

BOOL CTDLMarkdownPreviewCtrl::Create(CWnd* pParentWnd, const RECT& rect)
{
	AfxEnableControlContainer();

	if (!CWebBrowserCtrl::Create(_T(""), (WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN), rect, pParentWnd, IDC_PREVIEW))
		return FALSE;

	ModifyStyleEx(0, WS_EX_CLIENTEDGE, 0);
	m_ncBorder.Initialize(GetSafeHwnd());

	SetSilent(TRUE);
	SetRegisterAsDropTarget(FALSE);

	return TRUE;
}

void CTDLMarkdownPreviewCtrl::SetCustomCss(const CString& sCss)
{
	s_sCustomCss = sCss;
}

CString CTDLMarkdownPreviewCtrl::GetCustomCss()
{
	return s_sCustomCss;
}

void CTDLMarkdownPreviewCtrl::SetCustomColours(COLORREF crBack, COLORREF crText)
{
	s_crCustomBack = crBack;
	s_crCustomText = crText;
}

void CTDLMarkdownPreviewCtrl::SetDarkModeOverride(BOOL bEnable)
{
	s_bDarkModeOverride = bEnable;
}

BOOL CTDLMarkdownPreviewCtrl::GetDarkModeOverride()
{
	return s_bDarkModeOverride;
}

CString CTDLMarkdownPreviewCtrl::GetStyleFolder()
{
	return FileMisc::GetAppResourceFolder(_T("Resources\\Markdown-Styles"));
}

CString CTDLMarkdownPreviewCtrl::GetDefaultStyleFile()
{
	CString sPath;
	FileMisc::MakePath(sPath, NULL, _T("Resources\\Markdown-Styles"), _T("Default"), _T("css"));
	return sPath;
}

int CTDLMarkdownPreviewCtrl::GetStyleFiles(CStringArray& aStyleFiles)
{
	aStyleFiles.RemoveAll();

	CStringArray aFullPaths;
	FileMisc::FindFiles(GetStyleFolder(), aFullPaths, FALSE, _T("*.css"));

	for (int nFile = 0; nFile < aFullPaths.GetSize(); nFile++)
	{
		CString sFileName(FileMisc::GetFileNameFromPath(aFullPaths[nFile], TRUE));
		CString sStyleFile;
		FileMisc::MakePath(sStyleFile, NULL, _T("Resources\\Markdown-Styles"), sFileName, NULL);

		aStyleFiles.Add(sStyleFile);
	}

	Misc::SortArray(aStyleFiles);
	return aStyleFiles.GetSize();
}

CString CTDLMarkdownPreviewCtrl::GetStyleDisplayName(LPCTSTR szStyleFile)
{
	return FileMisc::GetFileNameFromPath(szStyleFile, FALSE);
}

CString CTDLMarkdownPreviewCtrl::GetStyleFileKey(LPCTSTR szStyleFile)
{
	if (Misc::IsEmpty(szStyleFile))
		return _T("");

	const CString sStyleFolder(GetStyleFolder());
	const CString sAppFolder(FileMisc::GetAppFolder());

	CString sFullPath(FileMisc::GetFullPath(szStyleFile, sAppFolder));

	if (!FileMisc::IsPathInFolder(sFullPath, sStyleFolder))
	{
		CString sAltPath(FileMisc::GetFullPath(szStyleFile, sStyleFolder));

		if (!FileMisc::IsPathInFolder(sAltPath, sStyleFolder))
			return _T("");

		sFullPath = sAltPath;
	}

	CString sFileName(FileMisc::GetFileNameFromPath(sFullPath, TRUE));
	CString sKey;
	FileMisc::MakePath(sKey, NULL, _T("Resources\\Markdown-Styles"), sFileName, NULL);

	return sKey;
}

CString CTDLMarkdownPreviewCtrl::GetCurrentStyleFile()
{
	if (s_sCurrentStyleFile.IsEmpty())
		s_sCurrentStyleFile = GetDefaultStyleFile();

	return s_sCurrentStyleFile;
}

void CTDLMarkdownPreviewCtrl::SetCurrentStyleFile(LPCTSTR szStyleFile)
{
	CString sKey(GetStyleFileKey(szStyleFile));

	if (sKey.IsEmpty())
		sKey = GetDefaultStyleFile();

	s_sCurrentStyleFile = sKey;
}

BOOL CTDLMarkdownPreviewCtrl::LoadStyleFile(LPCTSTR szPath, CString& sCss, CString& sError)
{
	sCss.Empty();
	sError.Empty();

	CString sStyleKey(GetStyleFileKey(szPath));
	CString sFullPath;

	if (!sStyleKey.IsEmpty())
		sFullPath = FileMisc::GetFullPath(sStyleKey, FileMisc::GetAppFolder());
	else
		sFullPath = FileMisc::GetFullPath(szPath, FileMisc::GetAppFolder());

	if (!FileMisc::FileExists(sFullPath))
	{
		sError.Format(_T("Stylesheet not found:\n%s"), (LPCTSTR)sFullPath);
		return FALSE;
	}

	if (!FileMisc::LoadFile(sFullPath, sCss) || sCss.IsEmpty())
	{
		sError.Format(_T("Unable to read stylesheet:\n%s"), (LPCTSTR)sFullPath);
		return FALSE;
	}

	return TRUE;
}

BOOL CTDLMarkdownPreviewCtrl::ReloadStyleFile(LPCTSTR szPath, CString& sError)
{
	CString sCss;

	if (!LoadStyleFile(szPath, sCss, sError))
		return FALSE;

	SetCustomCss(sCss);
	SetCurrentStyleFile(szPath);

	POSITION pos = GetLivePreviews().GetHeadPosition();

	while (pos)
	{
		CTDLMarkdownPreviewCtrl* pPreview = GetLivePreviews().GetNext(pos);

		if (pPreview && ::IsWindow(pPreview->GetSafeHwnd()))
			pPreview->OnCssReloaded();
	}

	return TRUE;
}

void CTDLMarkdownPreviewCtrl::OnCssReloaded()
{
	if (m_bDocReady)
		WriteHtmlToDocument();

	HWND hParent = ::GetParent(GetSafeHwnd());

	if (hParent)
		::PostMessage(hParent, WM_SIMPLETEXT_STYLECHANGE, 0, 0);
}

void CTDLMarkdownPreviewCtrl::SetUITheme(const CUIThemeFile& theme)
{
	m_theme = theme;
}

void CTDLMarkdownPreviewCtrl::SetContentFont(HFONT hFont)
{
	m_bHasFont = FALSE;
	m_nLineHeight = 0;

	if (hFont && ::GetObject(hFont, sizeof(m_lfFont), &m_lfFont))
	{
		m_bHasFont = TRUE;

		HDC hdc = ::GetDC(NULL);

		if (hdc)
		{
			HGDIOBJ hOldFont = ::SelectObject(hdc, hFont);
			TEXTMETRIC tm;

			if (::GetTextMetrics(hdc, &tm))
				m_nLineHeight = (tm.tmHeight + tm.tmExternalLeading);

			::SelectObject(hdc, hOldFont);
			::ReleaseDC(NULL, hdc);
		}
	}
}

void CTDLMarkdownPreviewCtrl::Clear()
{
	m_sPendingFragment.Empty();
	SetHtml(_T(""));
}

int CTDLMarkdownPreviewCtrl::GetZoom()
{
	if (!GetSafeHwnd() || !m_bDocReady)
		return m_nZoom;

	VARIANT varOut;
	VariantInit(&varOut);

	try
	{
		ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, NULL, &varOut);

		if ((V_VT(&varOut) == VT_I4) && (V_I4(&varOut) > 0))
			m_nZoom = OpticalZoomToPercent(V_I4(&varOut));
	}
	catch (CException* e)
	{
		e->Delete();
	}

	VariantClear(&varOut);

	return m_nZoom;
}

BOOL CTDLMarkdownPreviewCtrl::ExecOpticalZoom(int nZoom)
{
	if (!GetSafeHwnd() || !m_bDocReady)
		return FALSE;

	CPreviewFocusPreserver focusPreserver(GetSafeHwnd());

	VARIANT varIn;
	VariantInit(&varIn);
	V_VT(&varIn) = VT_I4;
	V_I4(&varIn) = ZoomPercentToOptical(nZoom);

	BOOL bOK = FALSE;

	try
	{
		ExecWB(OLECMDID_OPTICAL_ZOOM, OLECMDEXECOPT_DONTPROMPTUSER, &varIn, NULL);
		bOK = TRUE;
	}
	catch (CException* e)
	{
		e->Delete();
	}

	VariantClear(&varIn);

	return bOK;
}

BOOL CTDLMarkdownPreviewCtrl::SetZoom(int nZoom)
{
	nZoom = max(10, min(OpticalZoomToPercent(1000), nZoom));

	if (!GetSafeHwnd())
	{
		m_nZoom = nZoom;
		return FALSE;
	}

	if (!m_bDocReady)
	{
		m_nZoom = nZoom;
		m_nPendingZoom = nZoom;
		return TRUE;
	}

	BOOL bOK = ExecOpticalZoom(nZoom);

	if (bOK)
		m_nZoom = nZoom;

	return bOK;
}

BOOL CTDLMarkdownPreviewCtrl::ResetZoom()
{
	return SetZoom(DEFAULT_ZOOM);
}

BOOL CTDLMarkdownPreviewCtrl::ZoomIn()
{
	return SetZoom(GetZoom() + ZOOM_STEP);
}

BOOL CTDLMarkdownPreviewCtrl::ZoomOut()
{
	return SetZoom(GetZoom() - ZOOM_STEP);
}

BOOL CTDLMarkdownPreviewCtrl::CopySelection()
{
	return ExecCommand(OLECMDID_COPY);
}

BOOL CTDLMarkdownPreviewCtrl::CopyHtml()
{
	if (m_sHtml.IsEmpty() || !GetSafeHwnd())
		return FALSE;

	return Misc::CopyTexttoClipboard(m_sHtml, GetSafeHwnd());
}

BOOL CTDLMarkdownPreviewCtrl::SelectAll()
{
	return ExecCommand(OLECMDID_SELECTALL);
}

BOOL CTDLMarkdownPreviewCtrl::HasSelection()
{
	if (!GetSafeHwnd() || !m_bDocReady)
		return FALSE;

	LPDISPATCH pDispatch = GetDocument();

	if (!pDispatch)
		return FALSE;

	IHTMLDocument2* pDoc = NULL;
	HRESULT hr = pDispatch->QueryInterface(IID_IHTMLDocument2, (void**)&pDoc);
	pDispatch->Release();

	if (FAILED(hr) || !pDoc)
		return FALSE;

	BOOL bHasSelection = FALSE;
	IHTMLSelectionObject* pSelection = NULL;

	if (SUCCEEDED(pDoc->get_selection(&pSelection)) && pSelection)
	{
		BSTR bstrType = NULL;

		if (SUCCEEDED(pSelection->get_type(&bstrType)) && bstrType)
		{
			if (lstrcmpi(bstrType, _T("None")) != 0)
				bHasSelection = TRUE;

			::SysFreeString(bstrType);
		}

		pSelection->Release();
	}

	pDoc->Release();

	return bHasSelection;
}

void CTDLMarkdownPreviewCtrl::FocusDocument()
{
	HWND hIeServer = FindIeServerWindow(GetSafeHwnd());

	if (hIeServer)
		::SetFocus(hIeServer);
}

BOOL CTDLMarkdownPreviewCtrl::ExecCommand(long nCmdID)
{
	if (!GetSafeHwnd() || !m_bDocReady)
		return FALSE;

	try
	{
		ExecWB(nCmdID, OLECMDEXECOPT_DONTPROMPTUSER, NULL, NULL);
		return TRUE;
	}
	catch (CException* e)
	{
		e->Delete();
		return FALSE;
	}
}

void CTDLMarkdownPreviewCtrl::EnsureBlankDocument()
{
	if (!GetSafeHwnd() || m_bDocReady || m_bNavigatingBlank)
		return;

	m_bNavigatingBlank = TRUE;

	COleVariant vFlags(0L), vFrame(_T("")), vData(_T("")), vHeaders(_T(""));
	Navigate(_T("about:blank"), &vFlags, &vFrame, &vData, &vHeaders);
}

BOOL CTDLMarkdownPreviewCtrl::SetHtml(const CString& sHtmlFragment)
{
	if (!GetSafeHwnd())
		return FALSE;

	m_sPendingFragment = sHtmlFragment;
	m_bHasPendingFragment = TRUE;

	if (!m_bDocReady)
	{
		EnsureBlankDocument();
		return TRUE;
	}

	m_bHasPendingFragment = FALSE;
	return WriteHtmlToDocument();
}

BOOL CTDLMarkdownPreviewCtrl::WriteHtmlToDocument()
{
	HWND hwndPreview = GetSafeHwnd();

	if (!hwndPreview)
		return FALSE;

	CPreviewFocusPreserver focusPreserver(hwndPreview);

	LPDISPATCH pDispatch = GetDocument();

	if (!pDispatch)
		return FALSE;

	IHTMLDocument2* pDoc = NULL;
	HRESULT hr = pDispatch->QueryInterface(IID_IHTMLDocument2, (void**)&pDoc);
	pDispatch->Release();

	if (FAILED(hr) || !pDoc)
		return FALSE;

	ApplyHostUIHandler(pDoc);

	const CString sHtml = BuildHtmlDocument(m_sPendingFragment);
	m_sHtml = sHtml;
	const BSTR bstrHtml = ::SysAllocString(sHtml);
	BOOL bOK = FALSE;

	if (bstrHtml)
	{
		SAFEARRAY* psa = ::SafeArrayCreateVector(VT_VARIANT, 0, 1);
		LONG nIndex = 0;
		VARIANT var;
		VariantInit(&var);
		V_VT(&var) = VT_BSTR;
		V_BSTR(&var) = bstrHtml;

		if (psa && SUCCEEDED(::SafeArrayPutElement(psa, &nIndex, &var)))
		{
			hr = pDoc->write(psa);

			if (SUCCEEDED(hr))
				hr = pDoc->close();

			bOK = SUCCEEDED(hr);

			if (bOK)
			{
				ApplyHostUIHandler(pDoc);

				if (GetSafeHwnd())
				{
					::RedrawWindow(GetSafeHwnd(), NULL, NULL,
								   (RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW));
				}
			}
		}

		if (psa)
			::SafeArrayDestroy(psa);

		::SysFreeString(bstrHtml);
	}

	pDoc->Release();

	return bOK;
}

CString CTDLMarkdownPreviewCtrl::BuildCss() const
{
	CString sCustomCss(s_sCustomCss);
	sCustomCss.Trim();

	CString sCss;

	if (!sCustomCss.IsEmpty())
	{
		sCss = sCustomCss;

		if (s_bDarkModeOverride && CDarkMode::IsEnabled())
		{
			CString sOverrideCss(GetDarkOverrideCss());

			if (!sOverrideCss.IsEmpty())
			{
				sCss += _T("\n");
				sCss += sOverrideCss;
			}
		}
	}
	else
	{
		sCss = GetDefaultCss(m_bHasFont ? &m_lfFont : NULL, m_nLineHeight);
	}

	return sCss;
}

CString CTDLMarkdownPreviewCtrl::GetDefaultCss(const LOGFONT* pLogFont, int nLineHeight)
{
	const MDCSSCOLOURS cols = GetMarkdownCssColours();

	const COLORREF crBack = cols.crBack;
	const COLORREF crText = cols.crText;
	const COLORREF crMuted = cols.crMuted;
	const COLORREF crBorder = cols.crBorder;
	const COLORREF crCodeBack = cols.crCodeBack;
	const COLORREF crLink = cols.crLink;
	const COLORREF crTableAlt = cols.crTableAlt;

	CString sFontFamily = _T("'Segoe UI', Arial, sans-serif");
	int nFontHeight = 15;
	CString sLineHeight = _T("normal");
	const int nDPI = max(1, GraphicsMisc::GetSystemDPI());

	if (pLogFont)
	{
		if (pLogFont->lfFaceName[0] != _T('\0'))
		{
			CString sFace(pLogFont->lfFaceName);
			sFace.Replace(_T("'"), _T("\\'"));
			sFontFamily.Format(_T("'%s', 'Segoe UI', Arial, sans-serif"), (LPCTSTR)sFace);
		}

		if (pLogFont->lfHeight != 0)
			nFontHeight = MulDiv(abs(pLogFont->lfHeight), 96, nDPI);
	}

	if (nLineHeight > 0)
		sLineHeight.Format(_T("%dpx"), MulDiv(nLineHeight, 96, nDPI));

	CString sCss;
	sCss.Format(_T(
		"html, body { margin: 0; padding: 0; background: %s; color: %s; }\n"
		"body { padding: 10px 12px; font-family: %s; font-size: %dpx; line-height: %s; word-wrap: break-word; }\n"
		"body > *:last-child { margin-bottom: 0 !important; }\n"
		"body > p:first-child, body > ul:first-child, body > ol:first-child, body > dl:first-child, body > blockquote:first-child, body > table:first-child, body > pre:first-child { margin-top: 1em; }\n"
		"body > h1:first-child, body > h2:first-child, body > h3:first-child, body > h4:first-child, body > h5:first-child, body > h6:first-child { margin-top: 0; }\n"
		"body > *:first-child > *:first-child, body > *:first-child > *:first-child > *:first-child, body > *:first-child > *:first-child > *:first-child > *:first-child { margin-top: 0; }\n"
		"h1, h2, h3, h4, h5, h6 { margin: 1.2em 0 0.6em; font-weight: 600; line-height: 1.25; }\n"
		"h1 { font-size: 2em; }\n"
		"h2 { font-size: 1.5em; border-bottom: 1px solid %s; padding-bottom: 0.3em; }\n"
		"h3 { font-size: 1.25em; }\n"
		"h4 { font-size: 1em; }\n"
		"h5, h6 { font-size: 0.875em; color: %s; }\n"
		"p, blockquote, ul, ol, dl, table, pre { margin-top: 0; margin-bottom: 1em; }\n"
		"a { color: %s; text-decoration: none; }\n"
		"a:hover { text-decoration: underline; }\n"
		"strong { font-weight: 600; }\n"
		"hr { height: 0; margin: 1.5em 0; padding: 0; background: transparent; border: 0; border-bottom: 1px solid %s; }\n"
		"blockquote { margin-left: 0; padding: 0 1em; color: %s; border-left: 0.25em solid %s; }\n"
		"blockquote > :first-child { margin-top: 0; }\n"
		"blockquote > :last-child { margin-bottom: 0; }\n"
		"ul, ol { padding-left: 2em; }\n"
		"ul ul, ul ol, ol ol, ol ul { margin-top: 0; margin-bottom: 0; }\n"
		"li + li { margin-top: 0.25em; }\n"
		"li > p { margin-top: 1em; }\n"
		"code, pre { font-family: Consolas, 'Courier New', monospace; background-color: %s; border-radius: 3px; }\n"
		"code { padding: 0.2em 0.4em; font-size: 85%%; }\n"
		"pre { padding: 12px; overflow: auto; line-height: 1.45; }\n"
		"pre code { padding: 0; background-color: transparent; border: 0; font-size: 100%%; }\n"
		"table { border-collapse: collapse; border-spacing: 0; }\n"
		"table th, table td { padding: 6px 13px; border: 1px solid %s; }\n"
		"table th { font-weight: 600; background-color: %s; }\n"
		"table tr:nth-child(2n) { background-color: %s; }\n"
		"img { max-width: 100%%; }\n"
		"kbd { display: inline-block; padding: 3px 5px; font: 11px Consolas, 'Courier New', monospace; line-height: 10px; border: 1px solid %s; border-radius: 3px; }\n"),
		(LPCTSTR)FormatColour(crBack),
		(LPCTSTR)FormatColour(crText),
		(LPCTSTR)sFontFamily,
		nFontHeight,
		(LPCTSTR)sLineHeight,
		(LPCTSTR)FormatColour(crBorder),
		(LPCTSTR)FormatColour(crMuted),
		(LPCTSTR)FormatColour(crLink),
		(LPCTSTR)FormatColour(crBorder),
		(LPCTSTR)FormatColour(crMuted),
		(LPCTSTR)FormatColour(crBorder),
		(LPCTSTR)FormatColour(crCodeBack),
		(LPCTSTR)FormatColour(crBorder),
		(LPCTSTR)FormatColour(crTableAlt),
		(LPCTSTR)FormatColour(crTableAlt),
		(LPCTSTR)FormatColour(crBorder));

	return sCss;
}

CString CTDLMarkdownPreviewCtrl::BuildHtmlDocument(const CString& sHtmlFragment) const
{
	CString sHtml;
	sHtml.Format(_T("<!DOCTYPE html>\n<html><head>\n")
				 _T("<meta http-equiv=\"X-UA-Compatible\" content=\"IE=edge\">\n")
				 _T("<meta http-equiv=\"Content-Type\" content=\"text/html; charset=utf-8\">\n")
				 _T("<style type=\"text/css\">\n%s\n</style>\n")
				 _T("</head><body>\n%s\n</body></html>"),
				 (LPCTSTR)BuildCss(),
				 (LPCTSTR)sHtmlFragment);

	return sHtml;
}

void CTDLMarkdownPreviewCtrl::OpenLink(const CString& sUrl) const
{
	CString sTaskFile;
	DWORD dwTaskID = 0;

	if (TDCTASKLINK::Parse(sUrl, TRUE, _T(""), dwTaskID, sTaskFile))
	{
		if (AfxGetMainWnd())
			AfxGetMainWnd()->SendMessage(WM_TDCM_SELECTTASK, dwTaskID, (LPARAM)(LPCTSTR)sTaskFile);

		return;
	}

	CString sTarget = sUrl;

	if (WebMisc::IsFileURI(sUrl))
	{
		if (!WebMisc::DecodeFileURI(sUrl, sTarget))
			return;
	}
	else if (sUrl.Left(4).CompareNoCase(_T("www.")) == 0)
	{
		sTarget = (_T("http://") + sUrl);
	}

	FileMisc::Run(GetSafeHwnd(), sTarget);
}

void CTDLMarkdownPreviewCtrl::OnDestroy()
{
	CWebBrowserCtrl::OnDestroy();
}

void CTDLMarkdownPreviewCtrl::OnSetFocus(CWnd* pOldWnd)
{
	CWebBrowserCtrl::OnSetFocus(pOldWnd);
	FocusDocument();
}

void CTDLMarkdownPreviewCtrl::BeforeNavigate2(LPDISPATCH /*pDisp*/, VARIANT* pUrl, VARIANT* /*pFlags*/,
											  VARIANT* /*pTargetFrameName*/, VARIANT* /*pPostData*/,
											  VARIANT* /*pHeaders*/, VARIANT_BOOL* pCancel)
{
	if (!pCancel)
		return;

	*pCancel = AFX_OLE_FALSE;

	if (!pUrl || (V_VT(pUrl) != VT_BSTR))
		return;

	const CString sUrl(V_BSTR(pUrl));

	if (sUrl.IsEmpty() || WebMisc::IsAboutBlank(sUrl) || (sUrl.Left(1) == _T("#")))
		return;

	*pCancel = AFX_OLE_TRUE;
	OpenLink(sUrl);
}

void CTDLMarkdownPreviewCtrl::OnDocumentComplete(LPDISPATCH pDisp, VARIANT* pUrl)
{
	UNREFERENCED_PARAMETER(pDisp);
	UNREFERENCED_PARAMETER(pUrl);

	m_bDocReady = TRUE;
	m_bNavigatingBlank = FALSE;

	if (m_bHasPendingFragment)
	{
		m_bHasPendingFragment = FALSE;
		WriteHtmlToDocument();
	}

	if (m_nPendingZoom > 0)
	{
		const int nZoom = m_nPendingZoom;
		m_nPendingZoom = 0;

		SetZoom(nZoom);
	}

	HWND hParent = ::GetParent(GetSafeHwnd());

	if (hParent)
		::PostMessage(hParent, WM_SIMPLETEXT_PREVIEWREADY, 0, 0);
}

void CTDLMarkdownPreviewCtrl::ApplyHostUIHandler(IHTMLDocument2* pDoc)
{
	if (!pDoc)
		return;

	ICustomDoc* pCustom = NULL;
	HRESULT hr = pDoc->QueryInterface(__uuidof(ICustomDoc), (void**)&pCustom);

	if (SUCCEEDED(hr) && pCustom)
	{
		pCustom->SetUIHandler(static_cast<IDocHostUIHandler*>(this));
		pCustom->Release();
	}
}

/////////////////////////////////////////////////////////////////////////////
// IDocHostUIHandler

STDMETHODIMP CTDLMarkdownPreviewCtrl::QueryInterface(REFIID riid, void** ppv)
{
	if (!ppv)
		return E_POINTER;

	*ppv = NULL;

	if ((riid == __uuidof(IUnknown)) || (riid == __uuidof(IDocHostUIHandler)))
	{
		*ppv = static_cast<IDocHostUIHandler*>(this);
		AddRef();
		return S_OK;
	}

	return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) CTDLMarkdownPreviewCtrl::AddRef()
{
	return 1;
}

STDMETHODIMP_(ULONG) CTDLMarkdownPreviewCtrl::Release()
{
	return 1;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::ShowContextMenu(DWORD /*dwID*/, POINT* ppt,
													  IUnknown* /*pcmdtReserved*/, IDispatch* /*pdispReserved*/)
{
	if (!GetSafeHwnd() || !ppt)
		return S_FALSE;

	CEnMenu menu;

	if (!menu.LoadMenu(IDR_MISC, GetSafeHwnd(), TRUE))
		return S_FALSE;

	CMenu* pPopup = menu.GetSubMenu(MM_MARKDOWNPREVIEW);

	if (!pPopup)
		return S_FALSE;

	const int nZoom = GetZoom();

	CEnString sZoomFormat(IDS_MARKDOWNPREVIEW_ZOOM);
	CString sZoom;
	sZoom.Format(sZoomFormat, nZoom);

	pPopup->InsertMenu(0, MF_BYPOSITION | MF_STRING | MF_GRAYED, 0, sZoom);
	pPopup->InsertMenu(1, MF_BYPOSITION | MF_SEPARATOR, 0, static_cast<LPCTSTR>(NULL));
	pPopup->EnableMenuItem(ID_COMMENTS_ZOOMRESET, MF_BYCOMMAND |
						   ((nZoom == DEFAULT_ZOOM) ? MF_GRAYED : MF_ENABLED));

	const UINT nCmdID = (UINT)::TrackPopupMenu(*pPopup,
											   (TPM_RETURNCMD | TPM_LEFTALIGN | TPM_LEFTBUTTON),
											   ppt->x, ppt->y, 0, GetSafeHwnd(), NULL);

	switch (nCmdID)
	{
	case ID_COMMENTS_COPY:
		CopySelection();
		break;

	case ID_COMMENTS_COPYHTML:
		CopyHtml();
		break;

	case ID_COMMENTS_SELECTALL:
		SelectAll();
		break;

	case ID_COMMENTS_ZOOMIN:
		ZoomIn();
		break;

	case ID_COMMENTS_ZOOMOUT:
		ZoomOut();
		break;

	case ID_COMMENTS_ZOOMRESET:
		ResetZoom();
		break;
	}

	FocusDocument();

	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::GetHostInfo(DOCHOSTUIINFO* pInfo)
{
	if (!pInfo)
		return E_POINTER;

	pInfo->cbSize = sizeof(DOCHOSTUIINFO);
	pInfo->dwFlags = (DOCHOSTUIFLAG_THEME | DOCHOSTUIFLAG_NO3DBORDER | DOCHOSTUIFLAG_DPI_AWARE);
	pInfo->dwDoubleClick = DOCHOSTUIDBLCLK_DEFAULT;
	pInfo->pchHostCss = NULL;
	pInfo->pchHostNS = NULL;

	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::ShowUI(DWORD /*dwID*/, IOleInPlaceActiveObject* /*pActiveObject*/,
											 IOleCommandTarget* /*pCommandTarget*/, IOleInPlaceFrame* /*pFrame*/,
											 IOleInPlaceUIWindow* /*pDoc*/)
{
	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::HideUI()
{
	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::UpdateUI()
{
	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::EnableModeless(BOOL /*fEnable*/)
{
	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::OnDocWindowActivate(BOOL /*fActivate*/)
{
	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::OnFrameWindowActivate(BOOL /*fActivate*/)
{
	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::ResizeBorder(LPCRECT /*prcBorder*/, IOleInPlaceUIWindow* /*pUIWindow*/,
												   BOOL /*fFrameWindow*/)
{
	return S_OK;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::TranslateAccelerator(LPMSG /*lpMsg*/, const GUID* /*pguidCmdGroup*/,
														   DWORD /*nCmdID*/)
{
	return S_FALSE;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::GetOptionKeyPath(LPOLESTR* pchKey, DWORD /*dw*/)
{
	if (pchKey)
		*pchKey = NULL;

	return S_FALSE;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::GetDropTarget(IDropTarget* /*pDropTarget*/, IDropTarget** ppDropTarget)
{
	if (ppDropTarget)
		*ppDropTarget = NULL;

	return E_NOTIMPL;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::GetExternal(IDispatch** ppDispatch)
{
	if (ppDispatch)
		*ppDispatch = NULL;

	return S_FALSE;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::TranslateUrl(DWORD /*dwTranslate*/, OLECHAR* /*pchURLIn*/,
												   OLECHAR** ppchURLOut)
{
	if (ppchURLOut)
		*ppchURLOut = NULL;

	return S_FALSE;
}

STDMETHODIMP CTDLMarkdownPreviewCtrl::FilterDataObject(IDataObject* /*pDO*/, IDataObject** ppDORet)
{
	if (ppDORet)
		*ppDORet = NULL;

	return E_NOTIMPL;
}
