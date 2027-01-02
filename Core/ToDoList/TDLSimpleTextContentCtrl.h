#if !defined(AFX_TDLSIMPLETEXTCONTENTCTRL_H__E9A5D982_4D40_43B2_A071_E3BE70D122B7__INCLUDED_)
#define AFX_TDLSIMPLETEXTCONTENTCTRL_H__E9A5D982_4D40_43B2_A071_E3BE70D122B7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// tdlcommentsctrl.h : header file
//

#include <afxtempl.h>

#include "..\shared\urlricheditctrl.h"
#include "..\shared\menuiconmgr.h"

#include "..\Interfaces\richeditspellcheck.h"
#include "..\Interfaces\IContentControl.h"

/////////////////////////////////////////////////////////////////////////////

// Messages for toggling editor display options on the underlying control
const UINT WM_SETWORDWRAP = (WM_USER + 1);
const UINT WM_GETWORDWRAP = (WM_USER + 2);
const UINT WM_SETSHOWALLCHARS = (WM_USER + 3);
const UINT WM_GETSHOWALLCHARS = (WM_USER + 4);
const UINT WM_SIMPLETEXT_STATECHANGE = (WM_USER + 5);

/////////////////////////////////////////////////////////////////////////////
// CTDLSimpleTextContentCtrl window

class CTDLSimpleTextContentCtrl : public CUrlRichEditCtrl, public IContentControl
{
// Construction
public:
	CTDLSimpleTextContentCtrl();
	virtual ~CTDLSimpleTextContentCtrl();
	
	BOOL Create(DWORD dwStyle, const RECT& rect, CWnd* pParentWnd, UINT nID);

	// IContentControl implementation
	int GetContent(unsigned char* pContent) const;
	bool SetContent(const unsigned char* pContent, int nLength, bool bResetSelection);
	LPCWSTR GetTypeID() const;
	int GetTextContent(LPTSTR szContent, int nLength = -1) const;
	bool SetTextContent(LPCTSTR szContent, bool bResetSelection);
	bool InsertTextContent(LPCWSTR szContent, bool bAtEnd);
	void SetReadOnly(bool bReadOnly);
	void Enable(bool bEnable);
	HWND GetHwnd() const;
	void Release();
	bool ProcessMessage(MSG* pMsg);
	bool DoIdleProcessing();
	void FilterToolTipMessage(MSG* pMsg);
	ISpellCheck* GetSpellCheckInterface();
	bool Undo();
	bool Redo();
	void SetUITheme(const UITHEME* pTheme);
	void SetContentFont(HFONT hFont);
	void SavePreferences(IPreferences* pPrefs, LPCWSTR szKey) const;
	void LoadPreferences(const IPreferences* pPrefs, LPCWSTR szKey, bool bAppOnly);
	bool FindReplaceAll(LPCTSTR szFind, LPCTSTR szReplace, bool bCaseSensitive, bool bWholeWord);

	// global settings
	static void SetPasteSourceUrls(BOOL bPasteUrls) { s_bPasteSourceUrls = bPasteUrls; }
	static void SetTabIndentWithSpaces(BOOL bSpaces) { s_bTabIndentWithSpaces = bSpaces; }
	static BOOL IsTabIndentWithSpaces() { return s_bTabIndentWithSpaces; }
	static void EnableInlineSpellChecking(BOOL bEnable) { s_bInlineSpellChecking = bEnable; }
	static BOOL IsInlineSpellCheckingEnabled() { return s_bInlineSpellChecking; }
	static void SetTabSize(int nTabSize);
	static int GetTabSize() { return s_nTabSize; }
	static void SetCommentsColors(COLORREF crBack, COLORREF crText);
	static COLORREF GetCommentsBackgroundColor() { return s_crCommentsBack; }
	static COLORREF GetCommentsTextColor() { return s_crCommentsText; }

	static void SetBulletPrefixes(const CStringArray& aPrefixes);
	static const CStringArray& GetBulletPrefixes();
	static int GetDefaultBulletPrefixes(CStringArray& aPrefixes);

protected:
	BOOL m_bWordWrap;
	BOOL m_bShowAllChars;
	BOOL m_bClearUndoAfterAutoIndent;
	BOOL m_bApplyingCommentsColors;
	int m_nNumParagraphsFormatted;

	CRichEditSpellCheck m_reSpellCheck;
	CMenuIconMgr m_mgrMenuIcons;

	static BOOL s_bInlineSpellChecking;
	static BOOL s_bPasteSourceUrls;
	static BOOL s_bTabIndentWithSpaces;
	static int s_nTabSize;
	static COLORREF s_crCommentsBack;
	static COLORREF s_crCommentsText;
	static CStringArray s_aBulletPrefixes;
	static BOOL s_bBulletPrefixesSet;

protected:
	virtual void PreSubclassWindow();
	virtual int GetTabWidth() const { return s_nTabSize; }

protected:
	afx_msg void OnContextMenu(CWnd* pWnd, CPoint point);
	afx_msg BOOL OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message);
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg BOOL OnHelpInfo(HELPINFO* lpHelpInfo);
	afx_msg void OnCommentsMenuCmd(UINT nCmdID);
	afx_msg void OnUpdateCommentsMenuCmd(CCmdUI* pCmdUI);
	afx_msg BOOL OnChangeText();
	afx_msg BOOL OnKillFocus();
	afx_msg BOOL OnGetTooltip(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg UINT OnGetDlgCode();
	afx_msg LRESULT OnSetWordWrap(WPARAM wp, LPARAM lp);
	afx_msg LRESULT OnGetWordWrap(WPARAM wp, LPARAM lp);
	afx_msg LRESULT OnSetShowAllChars(WPARAM wp, LPARAM lp);
	afx_msg LRESULT OnGetShowAllChars(WPARAM wp, LPARAM lp);
	afx_msg void OnPaint();
	afx_msg LRESULT OnSetFont(WPARAM wp, LPARAM lp);
	afx_msg LRESULT OnDropFiles(WPARAM wp, LPARAM lp);
	afx_msg LRESULT OnPaste(WPARAM wp, LPARAM lp);
	afx_msg LRESULT OnSetText(WPARAM wp, LPARAM lp);

	DECLARE_MESSAGE_MAP()

	virtual LRESULT SendNotifyCustomUrl(LPCTSTR szUrl) const;
	virtual HRESULT QueryAcceptData(LPDATAOBJECT lpdataobj, CLIPFORMAT FAR* lpcfFormat, DWORD reco, BOOL fReally, HGLOBAL hMetaPict);
	virtual LRESULT SendNotifyFailedUrl(LPCTSTR szUrl) const;
	virtual CLIPFORMAT GetAcceptableClipFormat(LPDATAOBJECT lpDataOb, CLIPFORMAT format);
	virtual void OnSelectPopupListItem(const CString& sSelItem);

protected:
	BOOL IsTDLClipboardEmpty() const;
	void SetWordWrap(BOOL bWrap);
	void SetShowAllChars(BOOL bShow);
	void ApplyCommentsColors();
	void DrawWhitespace(CDC& dc) const;
	BOOL Paste();
	BOOL CanPaste();
	void InitMenuIconManager();
	void ApplyAutoIndent();
	void ApplyAutoIndentToCaretParagraph();
	void ApplyAutoIndentRange(int nFrom, int nTo, BOOL bFullPass);
	bool ApplyAutoIndentToParagraph(int nParaStart, int nParaEnd, int nDpiX);
	bool ProcessEditingKey(UINT nVKey, BOOL bCtrl, BOOL bAlt, BOOL bShift);
	bool RemoveIndent();

	friend class CTDLSimpleTextContentCtrlTest;

};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_TDLSIMPLETEXTCONTENTCTRL_H__E9A5D982_4D40_43B2_A071_E3BE70D122B7__INCLUDED_)




