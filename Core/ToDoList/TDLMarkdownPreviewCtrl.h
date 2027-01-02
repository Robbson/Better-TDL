#if !defined(AFX_TDLMARKDOWNPREVIEWCTRL_H__8E6E1C3A_B7B3_4D2C_9B44_A0B1B5D0C7E1__INCLUDED_)
#define AFX_TDLMARKDOWNPREVIEWCTRL_H__8E6E1C3A_B7B3_4D2C_9B44_A0B1B5D0C7E1__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif

#include "..\Shared\WebBrowserCtrl.h"
#include "..\Shared\RichEditNcBorder.h"
#include "..\Interfaces\UIThemeFile.h"

#include <mshtml.h>
#include <mshtmhst.h>

const UINT WM_SIMPLETEXT_PREVIEWREADY = (WM_USER + 6);
const UINT WM_SIMPLETEXT_STYLECHANGE = (WM_USER + 7);

class CTDLMarkdownPreviewCtrl : public CWebBrowserCtrl, public IDocHostUIHandler
{
	DECLARE_DYNAMIC(CTDLMarkdownPreviewCtrl)

public:
	static const UINT IDC_PREVIEW = 1004;
	static const int DEFAULT_ZOOM = 100;
	static const int ZOOM_STEP = 10;

	CTDLMarkdownPreviewCtrl();
	virtual ~CTDLMarkdownPreviewCtrl();

	BOOL Create(CWnd* pParentWnd, const RECT& rect);
	void SetUITheme(const CUIThemeFile& theme);
	void SetContentFont(HFONT hFont);
	BOOL SetHtml(const CString& sHtmlFragment);
	void Clear();
	BOOL IsDocumentReady() const { return m_bDocReady; }

	int GetZoom();
	BOOL SetZoom(int nZoom);
	BOOL ResetZoom();
	BOOL ZoomIn();
	BOOL ZoomOut();
	BOOL CopySelection();
	BOOL CopyHtml();
	BOOL SelectAll();
	BOOL HasSelection();
	void FocusDocument();

	static void SetCustomCss(const CString& sCss);
	static CString GetCustomCss();
	static void SetCustomColours(COLORREF crBack, COLORREF crText);
	static void SetDarkModeOverride(BOOL bEnable);
	static BOOL GetDarkModeOverride();
	static CString GetDefaultCss(const LOGFONT* pLogFont = NULL, int nLineHeight = 0);
	static CString GetStyleFolder();
	static CString GetDefaultStyleFile();
	static int GetStyleFiles(CStringArray& aStyleFiles);
	static CString GetStyleDisplayName(LPCTSTR szStyleFile);
	static CString GetStyleFileKey(LPCTSTR szStyleFile);
	static CString GetCurrentStyleFile();
	static void SetCurrentStyleFile(LPCTSTR szStyleFile);
	static BOOL LoadStyleFile(LPCTSTR szPath, CString& sCss, CString& sError);
	static BOOL ReloadStyleFile(LPCTSTR szPath, CString& sError);

	// IDocHostUIHandler
	STDMETHOD(QueryInterface)(REFIID riid, void** ppv);
	STDMETHOD_(ULONG, AddRef)();
	STDMETHOD_(ULONG, Release)();
	STDMETHOD(ShowContextMenu)(DWORD dwID, POINT* ppt, IUnknown* pcmdtReserved, IDispatch* pdispReserved);
	STDMETHOD(GetHostInfo)(DOCHOSTUIINFO* pInfo);
	STDMETHOD(ShowUI)(DWORD dwID, IOleInPlaceActiveObject* pActiveObject, IOleCommandTarget* pCommandTarget, IOleInPlaceFrame* pFrame, IOleInPlaceUIWindow* pDoc);
	STDMETHOD(HideUI)();
	STDMETHOD(UpdateUI)();
	STDMETHOD(EnableModeless)(BOOL fEnable);
	STDMETHOD(OnDocWindowActivate)(BOOL fActivate);
	STDMETHOD(OnFrameWindowActivate)(BOOL fActivate);
	STDMETHOD(ResizeBorder)(LPCRECT prcBorder, IOleInPlaceUIWindow* pUIWindow, BOOL fFrameWindow);
	STDMETHOD(TranslateAccelerator)(LPMSG lpMsg, const GUID* pguidCmdGroup, DWORD nCmdID);
	STDMETHOD(GetOptionKeyPath)(LPOLESTR* pchKey, DWORD dw);
	STDMETHOD(GetDropTarget)(IDropTarget* pDropTarget, IDropTarget** ppDropTarget);
	STDMETHOD(GetExternal)(IDispatch** ppDispatch);
	STDMETHOD(TranslateUrl)(DWORD dwTranslate, OLECHAR* pchURLIn, OLECHAR** ppchURLOut);
	STDMETHOD(FilterDataObject)(IDataObject* pDO, IDataObject** ppDORet);

protected:
	CUIThemeFile m_theme;
	CRichEditNcBorder m_ncBorder;
	LOGFONT m_lfFont;
	int m_nLineHeight;
	BOOL m_bHasFont;
	BOOL m_bDocReady;
	BOOL m_bNavigatingBlank;
	BOOL m_bHasPendingFragment;
	CString m_sPendingFragment;
	CString m_sHtml;
	int m_nZoom;
	int m_nPendingZoom;

protected:
	void OpenLink(const CString& sUrl) const;
	void OnCssReloaded();
	BOOL WriteHtmlToDocument();
	void ApplyHostUIHandler(IHTMLDocument2* pDoc);
	CString BuildCss() const;
	CString BuildHtmlDocument(const CString& sHtmlFragment) const;
	void EnsureBlankDocument();
	BOOL ExecCommand(long nCmdID);
	BOOL ExecOpticalZoom(int nZoom);

protected:
	afx_msg void OnDestroy();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void BeforeNavigate2(LPDISPATCH pDisp, VARIANT* pUrl, VARIANT* pFlags,
								 VARIANT* pTargetFrameName, VARIANT* pPostData,
								 VARIANT* pHeaders, VARIANT_BOOL* pCancel);
	afx_msg void OnDocumentComplete(LPDISPATCH pDisp, VARIANT* pUrl);

	DECLARE_MESSAGE_MAP()
	DECLARE_EVENTSINK_MAP()
};

#endif // !defined(AFX_TDLMARKDOWNPREVIEWCTRL_H__8E6E1C3A_B7B3_4D2C_9B44_A0B1B5D0C7E1__INCLUDED_)
