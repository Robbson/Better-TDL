#if !defined(AFX_TDLCOMMENTCTRL_H__852964E3_4ABD_4B66_88BA_F553177616F2__INCLUDED_)
#define AFX_TDLCOMMENTCTRL_H__852964E3_4ABD_4B66_88BA_F553177616F2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#include "..\shared\runtimedlg.h"
#include "..\Shared\binarydata.h"
#include "..\shared\wndPrompt.h"
#include "..\shared\entoolbar.h"
#include "..\shared\toolbarhelper.h"

#include "..\Interfaces\UIThemeFile.h"
#include "..\Interfaces\contentctrl.h"
#include "..\Interfaces\contenttypecombobox.h"

#include "TDLToolbar.h"
#include "TDLMarkdownPreviewCtrl.h"
#include "TDLMarkdownStyleComboBox.h"

/////////////////////////////////////////////////////////////////////////////
// PreferencesTaskDefPage.h : header file

class CTDCContentMgr;
class CShortcutManager;

/////////////////////////////////////////////////////////////////////////////

class CTDLCommentsCtrl : public CRuntimeDlg
{
	DECLARE_DYNAMIC(CTDLCommentsCtrl)

public:
	CTDLCommentsCtrl(BOOL bShowLabel, 
					 BOOL bShowToolbar, 
					 int nComboLenDLU, 
					 const CTDCContentMgr* pMgrContent = NULL, 
					 const CShortcutManager* pMgrShortcuts = NULL,
					 BOOL bShowFormatCombo = TRUE);

	virtual ~CTDLCommentsCtrl();

	BOOL Create(CWnd* pParent, UINT nID, const CRect& rPos = CRect(0, 0, 0, 0));
	BOOL IsCommentsEditable() const;

	void SetUITheme(const CUIThemeFile& theme);
	void SetContentFont(HFONT hFont);
	void SetCtrlStates(RT_CTRLSTATE nComboState, RT_CTRLSTATE nCommentsState);
	void SetPreferencesFilePath(LPCTSTR szFilePath);
	void SetWindowPrompts(LPCTSTR szComboPrompt, LPCTSTR szCommentsPrompt);

	BOOL GetSelectedFormat(CONTENTFORMAT& cf) const;
	BOOL SetSelectedFormat(const CONTENTFORMAT& cf);
	BOOL ChangeSelectedFormat(const CONTENTFORMAT& cf);
	BOOL IsFormat(const CONTENTFORMAT& cf) const { return m_ctrlComments.IsFormat(cf); }
	BOOL IsUpdatingFormat() const { return m_bUpdatingFormat; }

	BOOL GetContent(CString& sTextContent, CBinaryData& customContent) const;
	BOOL SetContent(const CString& sTextContent, const CBinaryData& customContent, BOOL bResetSelection);
	BOOL InsertTextContent(LPCWSTR szContent, BOOL bAtEnd);
	void ClearContent();

	BOOL IsSimpleTextContent() const;
	BOOL IsMarkdownPreviewActive() const { return m_bPreviewActive; }
	BOOL IsWordWrap() const;
	void SetWordWrap(BOOL bWrap);
	BOOL IsShowAllChars() const;
	void SetShowAllChars(BOOL bShow);

	BOOL FindReplaceAll(LPCTSTR szFind, LPCTSTR szReplace, BOOL bCaseSensitive, BOOL bWholeWord);
	BOOL FindText(LPCTSTR szFind, BOOL bCaseSensitive, BOOL bWholeWord);

	BOOL Undo() { return m_ctrlComments.Undo(); }
	BOOL Redo() { return m_ctrlComments.Redo(); }
	BOOL CanUndo() const { return m_ctrlComments.CanUndo(); }
	BOOL CanRedo() const { return m_ctrlComments.CanRedo(); }

	BOOL ProcessMessage(MSG* pMsg);
	BOOL DoIdleProcessing() { return m_ctrlComments.DoIdleProcessing(); }
	BOOL HasFocus() const;
	void UpdateAppPreferences();

	ISpellCheck* GetSpellCheckInterface() { return m_ctrlComments.GetSpellCheckInterface(); }

protected:
	enum
	{
		SIMPLETEXT_MODE_PLAINTEXT = 0,
		SIMPLETEXT_MODE_READMODE = 1,
		SIMPLETEXT_MODE_MARKDOWN = 2,
	};

protected:
	const CTDCContentMgr* m_pMgrContent;
	const CShortcutManager* m_pMgrShortcuts;

	CContentTypeComboBox m_cbCommentsFmt;
	CContentCtrl m_ctrlComments;
	CTDLMarkdownPreviewCtrl m_preview;
	CTDLMarkdownStyleComboBox m_cbMarkdownStyle;
	CUIThemeFile m_theme;
	CBrush m_brBack;
	HFONT m_hContentFont;
	CTDLToolbar m_toolbar;
	int m_nStyleComboItem;
	int m_nOptionsSepItem;
	BOOL m_bEditorToolsVisible;
	BOOL m_bRawHtmlToolVisible;
	TBBUTTON m_tbbWordWrap;
	TBBUTTON m_tbbShowAllChars;
	TBBUTTON m_tbbRawHtml;

	CToolbarHelper m_tbHelper;
	CWndPromptManager m_mgrPrompts;
	CString m_sCommentsPrompt, m_sComboPrompt;

	CString m_sPrefsFilePath;
	BOOL m_bReadOnlyComments;
	BOOL m_bShowLabel, m_bShowToolbar, m_bShowFormatCombo;
	int m_nSimpleTextMode;
	BOOL m_bMarkdownRawHtml;
	BOOL m_bPreviewActive;
	BOOL m_bPendingPreviewShow;
	BOOL m_bPendingPreviewFocus;
	HWND m_hwndPendingPrevFocus;

	CONTENTFORMAT m_cfLastCustom;
	CBinaryData m_LastCustomComments;
	BOOL m_bUpdatingFormat;

protected:
	int DoModal() { ASSERT(0); return IDCANCEL; }

	BOOL FindTextEx(LPCTSTR szFind, BOOL bCaseSensitive, BOOL bWholeWord);

	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();

protected:
	DECLARE_MESSAGE_MAP()

	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
	afx_msg void OnSelchangeCommentsformat();
	afx_msg void OnDestroy();
	afx_msg void OnSetFocus(CWnd* pOldWnd);
	afx_msg void OnEnable(BOOL bEnable);
	afx_msg void OnCommentsSelChange(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnCommentsSetFocus();

	afx_msg void OnSimpleTextModeCmd(UINT nID);
	afx_msg void OnUpdateSimpleTextMode(CCmdUI* pCmdUI);
	afx_msg void OnCommentsMarkdownRawHtml();
	afx_msg void OnUpdateCommentsMarkdownRawHtml(CCmdUI* pCmdUI);
	afx_msg void OnSelchangeMarkdownStyle();
	afx_msg void OnCommentsWordWrap();
	afx_msg void OnCommentsShowAllChars();
	afx_msg void OnUpdateCommentsWordWrap(CCmdUI* pCmdUI);
	afx_msg void OnUpdateCommentsShowAllChars(CCmdUI* pCmdUI);
	afx_msg LRESULT OnSimpleTextStateChange(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnSimpleTextStyleChange(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnPreviewReady(WPARAM wParam, LPARAM lParam);

	afx_msg LRESULT OnCommentsChange(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsDoHelp(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsKillFocus(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsWantSpellCheck(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsGetClipboard(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsHasClipboard(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsTaskLink(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsFailedLink(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsGetTooltip(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnCommentsGetAttributeList(WPARAM wParam, LPARAM lParam);

protected:
	void CalcCommentsCtrlRect(CRect& rCtrl, int cx = 0, int cy = 0) const;
	void SendCaretChange();
	BOOL UpdateControlFormat();
	BOOL UpdateControlFormat(const CONTENTFORMAT& cf);
	CString GetPreferencesKey() const;
	void SavePreferences() const;
	void LoadPreferences(BOOL bAppOnly);

	void LayoutComments(int cx = 0, int cy = 0);
	void InitSimpleTextToolbar();
	void RecreateSimpleTextToolbar();
	void UpdateSimpleTextToolbar();
	void UpdateMarkdownStyleCombo(BOOL bShow);
	void UpdateMarkdownStyleComboWidth();
	void UpdateSimpleTextToolbarItems(BOOL bShowEditorTools);
	void UpdateMarkdownRawHtmlTool(BOOL bShow);
	void LayoutMarkdownStyleCombo();
	void SyncMarkdownStyleCombo();
	void SetMarkdownStyleFile(LPCTSTR szStyleFile);
	void SetSimpleTextMode(int nMode);
	void UpdateSimpleTextMode(BOOL bFocusActive = FALSE);
	BOOL IsPreviewActive() const { return m_bPreviewActive; }
	BOOL IsMarkdownBridgeAvailable() const;
	BOOL EnsurePreviewCtrl();
	void RefreshPreview();
	void ShowPreviewBeforeHidingEditor();
	void RestoreFocusIfPreviewStole(HWND hwndPrevFocus);
	BOOL ConvertMarkdownToHtml(const CString& sMarkdown, CString& sHtml) const;
	CString GetBulletPrefixesText() const;
};

#endif // AFX_TDLCOMMENTCTRL_H__852964E3_4ABD_4B66_88BA_F553177616F2__INCLUDED_
