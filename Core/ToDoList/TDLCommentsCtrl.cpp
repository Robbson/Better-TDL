// TDLCommentsCtrl.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "TDLCommentsCtrl.h"
#include "TDCContentMgr.h"
#include "TDLSimpleTextContentCtrl.h"

#include "..\shared\graphicsmisc.h"
#include "..\shared\dlgunits.h"
#include "..\shared\misc.h"
#include "..\shared\autoflag.h"
#include "..\shared\themed.h"
#include "..\shared\enstring.h"
#include "..\shared\winclasses.h"
#include "..\shared\wclassdefines.h"
#include "..\shared\filemisc.h"

#include "..\Interfaces\contentMgr.h"
#include "..\interfaces\icontentcontrol.h"
#include "..\Interfaces\Preferences.h"

#include "..\3rdparty\XNamedColors.h"

#include <richedit.h>

/////////////////////////////////////////////////////////////////////////////

enum
{
	IDC_COMBOLABEL = 1001,
	IDC_COMBO,
	IDC_CTRL,
	IDC_MARKDOWNSTYLE = 1005,
};

const UINT ID_MARKDOWNSTYLEPLACEHOLDER = 34174;

const int LABELLEN_DLU = 40;

/////////////////////////////////////////////////////////////////////////////
// CTDLCommentsCtrl dialog

IMPLEMENT_DYNAMIC(CTDLCommentsCtrl, CRuntimeDlg)

CTDLCommentsCtrl::CTDLCommentsCtrl(BOOL bShowLabel, BOOL bShowToolbar, int nComboLenDLU, 
								   const CTDCContentMgr* pMgrContent, const CShortcutManager* pMsgShortcuts,
								   BOOL bShowFormatCombo)
	:
	m_pMgrContent(pMgrContent), 
	m_pMgrShortcuts(pMsgShortcuts),
	m_cbCommentsFmt(pMgrContent, IDI_NULL),
	m_hContentFont(NULL),
	m_nStyleComboItem(-1),
	m_nOptionsSepItem(-1),
	m_bEditorToolsVisible(FALSE),
	m_bRawHtmlToolVisible(FALSE),
	m_bReadOnlyComments(FALSE),
	m_bShowLabel(bShowLabel),
	m_bShowToolbar(bShowToolbar),
	m_bShowFormatCombo(bShowFormatCombo),
	m_nSimpleTextMode(SIMPLETEXT_MODE_PLAINTEXT),
	m_bMarkdownRawHtml(TRUE),
	m_bPreviewActive(FALSE),
	m_bPendingPreviewShow(FALSE),
	m_bPendingPreviewFocus(FALSE),
	m_hwndPendingPrevFocus(NULL),
	m_bUpdatingFormat(FALSE)
{
	ZeroMemory(&m_tbbWordWrap, sizeof(m_tbbWordWrap));
	ZeroMemory(&m_tbbShowAllChars, sizeof(m_tbbShowAllChars));
	ZeroMemory(&m_tbbRawHtml, sizeof(m_tbbRawHtml));

	int nComboOffsetDLU = 0;

	if (m_bShowLabel)
	{
		AddRCControl(_T("CONTROL"), WC_STATIC, CEnString(IDS_TDC_FIELD_COMMENTS), SS_CENTERIMAGE, 0, 0, 1, LABELLEN_DLU, 12, IDC_COMBOLABEL);
		nComboOffsetDLU = (LABELLEN_DLU + 3);
	}

	AddRCControl(_T("CONTROL"), WC_COMBOBOX, _T(""), 
					CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL | WS_TABSTOP,
					0, nComboOffsetDLU, 0, nComboLenDLU, 200, IDC_COMBO);
}

CTDLCommentsCtrl::~CTDLCommentsCtrl()
{
}

void CTDLCommentsCtrl::DoDataExchange(CDataExchange* pDX)
{
	CRuntimeDlg::DoDataExchange(pDX);

	DDX_Control(pDX, IDC_COMBO, m_cbCommentsFmt);
}

BEGIN_MESSAGE_MAP(CTDLCommentsCtrl, CRuntimeDlg)
	ON_WM_SIZE()
	ON_WM_SHOWWINDOW()
	ON_WM_CTLCOLOR()
	ON_WM_ERASEBKGND()
	ON_WM_SETFOCUS()
	ON_CBN_SELENDOK(IDC_COMBO, OnSelchangeCommentsformat)
	ON_NOTIFY(EN_SELCHANGE, IDC_CTRL, OnCommentsSelChange)
	ON_CONTROL(EN_SETFOCUS, IDC_CTRL, OnCommentsSetFocus)
	ON_COMMAND_RANGE(ID_COMMENTS_MODE_PLAINTEXT, ID_COMMENTS_MODE_MARKDOWN, OnSimpleTextModeCmd)
	ON_UPDATE_COMMAND_UI_RANGE(ID_COMMENTS_MODE_PLAINTEXT, ID_COMMENTS_MODE_MARKDOWN, OnUpdateSimpleTextMode)
	ON_COMMAND(ID_COMMENTS_MARKDOWN_RAWHTML, OnCommentsMarkdownRawHtml)
	ON_UPDATE_COMMAND_UI(ID_COMMENTS_MARKDOWN_RAWHTML, OnUpdateCommentsMarkdownRawHtml)
	ON_CBN_SELENDOK(IDC_MARKDOWNSTYLE, OnSelchangeMarkdownStyle)
	ON_COMMAND(ID_COMMENTS_WORDWRAP, OnCommentsWordWrap)
	ON_COMMAND(ID_COMMENTS_SHOWALLCHARS, OnCommentsShowAllChars)
	ON_UPDATE_COMMAND_UI(ID_COMMENTS_WORDWRAP, OnUpdateCommentsWordWrap)
	ON_UPDATE_COMMAND_UI(ID_COMMENTS_SHOWALLCHARS, OnUpdateCommentsShowAllChars)
	ON_MESSAGE(WM_SIMPLETEXT_STATECHANGE, OnSimpleTextStateChange)
	ON_MESSAGE(WM_SIMPLETEXT_STYLECHANGE, OnSimpleTextStyleChange)
	ON_MESSAGE(WM_SIMPLETEXT_PREVIEWREADY, OnPreviewReady)
	ON_REGISTERED_MESSAGE(WM_ICC_CONTENTCHANGE, OnCommentsChange)
	ON_REGISTERED_MESSAGE(WM_ICC_KILLFOCUS, OnCommentsKillFocus)
	ON_REGISTERED_MESSAGE(WM_ICC_WANTSPELLCHECK, OnCommentsWantSpellCheck)
	ON_REGISTERED_MESSAGE(WM_ICC_DOHELP, OnCommentsDoHelp)
	ON_REGISTERED_MESSAGE(WM_ICC_GETCLIPBOARD, OnCommentsGetClipboard)
	ON_REGISTERED_MESSAGE(WM_ICC_HASCLIPBOARD, OnCommentsHasClipboard)
	ON_REGISTERED_MESSAGE(WM_ICC_TASKLINK, OnCommentsTaskLink)
	ON_REGISTERED_MESSAGE(WM_ICC_FAILEDLINK, OnCommentsFailedLink)
	ON_REGISTERED_MESSAGE(WM_ICC_GETLINKTOOLTIP, OnCommentsGetTooltip)
	ON_REGISTERED_MESSAGE(WM_ICC_GETATTRIBUTELIST, OnCommentsGetAttributeList)
	ON_WM_DESTROY()
	ON_WM_ENABLE()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTDLCommentsCtrl message handlers

BOOL CTDLCommentsCtrl::Create(CWnd* pParent, UINT nID, const CRect& rPos)
{
	SetBordersDLU(0);

	return CRuntimeDlg::Create(NULL, (WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_CLIPCHILDREN | DS_SETFONT),
								WS_EX_CONTROLPARENT, rPos, pParent, nID);
}

BOOL CTDLCommentsCtrl::OnInitDialog()
{
	CRuntimeDlg::OnInitDialog();

	m_cfLastCustom.Empty();
	m_LastCustomComments.Empty();

	if (!m_bShowFormatCombo)
		m_cbCommentsFmt.ShowWindow(SW_HIDE);

	if (!m_sComboPrompt.IsEmpty())
		m_mgrPrompts.SetComboPrompt(m_cbCommentsFmt, m_sComboPrompt);

	// Toolbar
	if (m_bShowToolbar)
		InitSimpleTextToolbar();

	return TRUE;  // return TRUE unless you set the focus to a control
	// EXCEPTION: OCX Property Pages should return FALSE
}

void CTDLCommentsCtrl::SetWindowPrompts(LPCTSTR szComboPrompt, LPCTSTR szCommentsPrompt)
{
	ASSERT(GetSafeHwnd());

	m_sComboPrompt = szComboPrompt;
	m_sCommentsPrompt = szCommentsPrompt;

	if (m_cbCommentsFmt.GetSafeHwnd())
		m_mgrPrompts.SetComboPrompt(m_cbCommentsFmt, szComboPrompt);

	if (m_ctrlComments.GetSafeHwnd() && CWinClasses::IsEditControl(m_ctrlComments))
		m_mgrPrompts.SetEditPrompt(m_ctrlComments, szCommentsPrompt, TRUE);
}

void CTDLCommentsCtrl::SetContentFont(HFONT hFont)
{
	ASSERT(hFont);

	m_hContentFont = hFont;

	if (m_ctrlComments.GetSafeHwnd())
		m_ctrlComments.SetContentFont(hFont);

	if (m_preview.GetSafeHwnd())
	{
		m_preview.SetContentFont(hFont);

		if (IsPreviewActive())
			RefreshPreview();
	}
}

void CTDLCommentsCtrl::SetCtrlStates(RT_CTRLSTATE nComboState, RT_CTRLSTATE nCommentsState)
{
	switch (nComboState)
	{
		case RTCS_ENABLED:
			m_cbCommentsFmt.EnableWindow(TRUE);
			break;

		case RTCS_DISABLED:
		case RTCS_READONLY:
			m_cbCommentsFmt.EnableWindow(FALSE);
			break;
	}

	switch (nCommentsState)
	{
		case RTCS_ENABLED:
			m_ctrlComments.EnableWindow(TRUE);
			m_ctrlComments.SetReadOnly(FALSE);
			if (m_preview.GetSafeHwnd())
				m_preview.EnableWindow(TRUE);
			m_bReadOnlyComments = FALSE;
			break;

		case RTCS_DISABLED:
			if (HasFocus())
				GetParent()->SetFocus();

			m_ctrlComments.EnableWindow(FALSE);
			if (m_preview.GetSafeHwnd())
				m_preview.EnableWindow(FALSE);
			break;

		case RTCS_READONLY:
			m_ctrlComments.EnableWindow(TRUE);
			m_ctrlComments.SetReadOnly(TRUE);
			m_bReadOnlyComments = TRUE;
			break;
	}
}

void CTDLCommentsCtrl::OnSize(UINT nType, int cx, int cy)
{
	CRuntimeDlg::OnSize(nType, cx, cy);

	if (m_ctrlComments.GetSafeHwnd() || m_toolbar.GetSafeHwnd())
		LayoutComments(cx, cy);
}

void CTDLCommentsCtrl::OnShowWindow(BOOL bShow, UINT nStatus)
{
	CRuntimeDlg::OnShowWindow(bShow, nStatus);

	if (bShow && m_toolbar.GetSafeHwnd())
		LayoutComments();
}

void CTDLCommentsCtrl::LayoutComments(int cx, int cy)
{
	if (!GetSafeHwnd())
		return;

	CRect rClient;

	if ((cx <= 0) || (cy <= 0))
	{
		GetClientRect(rClient);
		cx = rClient.Width();
		cy = rClient.Height();
	}

	if (m_bShowLabel)
	{
		// Use the combo to position its label
		CRect rCombo = CDialogHelper::GetChildRect(&m_cbCommentsFmt);
		CRect rLabel = CDialogHelper::GetCtrlRect(this, IDC_COMBOLABEL);

		rLabel.top = rCombo.top;
		rLabel.bottom = rCombo.bottom;

		GetDlgItem(IDC_COMBOLABEL)->MoveWindow(rLabel);
	}

	int nTop = 0;
	const int nGap = CDlgUnits(this).ToPixelsY(2);

	if (m_bShowFormatCombo && m_cbCommentsFmt.GetSafeHwnd())
	{
		CRect rCombo = GetCtrlRect(IDC_COMBO);
		nTop = (rCombo.bottom + nGap);
	}

	if (m_toolbar.GetSafeHwnd() && (m_toolbar.GetStyle() & WS_VISIBLE))
	{
		UpdateMarkdownStyleComboWidth();

		int nToolbarHeight = m_toolbar.Resize(cx, CPoint(0, nTop));
		nToolbarHeight = max(0, (nToolbarHeight - 2));

		::SetWindowPos(m_toolbar.GetSafeHwnd(), NULL, 0, nTop, cx, nToolbarHeight,
					   (SWP_NOZORDER | SWP_NOACTIVATE));
		m_toolbar.Invalidate(FALSE);

		LayoutMarkdownStyleCombo();

		nTop += (nToolbarHeight + nGap);
	}

	CRect rComments(0, nTop, cx, cy);

	if (m_ctrlComments.GetSafeHwnd())
		m_ctrlComments.MoveWindow(rComments, FALSE);

	if (m_preview.GetSafeHwnd())
	{
		m_preview.MoveWindow(rComments, IsPreviewActive());

		if (IsPreviewActive())
		{
			::RedrawWindow(m_preview.GetSafeHwnd(), NULL, NULL,
						   (RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW));
		}
	}
}

HBRUSH CTDLCommentsCtrl::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CRuntimeDlg::OnCtlColor(pDC, pWnd, nCtlColor);

	if (m_bShowLabel && (nCtlColor == CTLCOLOR_STATIC))
	{
		pDC->SetTextColor(m_theme.crAppText);

		if (m_brBack.GetSafeHandle())
		{
			pDC->SetBkMode(TRANSPARENT);
			hbr = m_brBack;
		}
	}

	return hbr;
}

BOOL CTDLCommentsCtrl::OnEraseBkgnd(CDC* pDC)
{
	if (m_theme.crAppBackLight != CLR_NONE)
	{
		// clip out our children
		CSaveDC sdc(pDC);
		
		ExcludeCtrl(this, IDC_COMBO, pDC);
		ExcludeCtrl(this, IDC_CTRL, pDC);

		if (m_bShowLabel)
			ExcludeCtrl(this, IDC_COMBOLABEL, pDC);

		ExcludeChild(&m_toolbar, pDC);

		if (m_preview.GetSafeHwnd())
			ExcludeChild(&m_preview, pDC);

		CRect rClient;
		GetClientRect(rClient);

		pDC->FillSolidRect(rClient, m_theme.crAppBackLight);
		return TRUE;
	}

	return CRuntimeDlg::OnEraseBkgnd(pDC);
}

void CTDLCommentsCtrl::OnSelchangeCommentsformat() 
{
	// Cache current content
	CString sOldTextContent;
	CBinaryData oldCustomContent;
	CONTENTFORMAT cfOld = m_ctrlComments.GetContentFormat();
	BOOL bHadContent = GetContent(sOldTextContent, oldCustomContent);

	// Restore content if there was any
	if (UpdateControlFormat())
	{
		if (bHadContent)
		{
			CONTENTFORMAT cfNew = m_ctrlComments.GetContentFormat();

			if (!cfOld.FormatIsText() && cfNew.FormatIsText())
			{
				// If switching to a text format from a binary format
				// we save off the binary in case they decide to switch 
				// back without having made an edit
				m_cfLastCustom = cfOld;
				m_LastCustomComments = oldCustomContent;

				m_ctrlComments.SetTextContent(sOldTextContent, TRUE);
			}
			else
			{
				if (m_cfLastCustom == cfNew)
				{
					// if the new format is the same as the 'last' one
					// then restore the 'last' custom comments
					m_ctrlComments.SetContent(m_LastCustomComments, TRUE);
				}
				else
				{ 
					// just set the text format content
					m_ctrlComments.SetTextContent(sOldTextContent, TRUE);
				}

				m_cfLastCustom.Empty();
				m_LastCustomComments.Empty();
			}
		}
	}

	// Notify Parent
	GetParent()->SendMessage(WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(), CBN_SELENDOK), (LPARAM)GetSafeHwnd());
}

void CTDLCommentsCtrl::OnCommentsSelChange(NMHDR* /*pNMHDR*/, LRESULT* pResult)
{
	*pResult = 0;

	SendCaretChange();
}

void CTDLCommentsCtrl::OnCommentsSetFocus()
{
	SendCaretChange();
}

void CTDLCommentsCtrl::SendCaretChange()
{
	HWND hwnd = m_ctrlComments.GetSafeHwnd();

	if (!hwnd || !m_ctrlComments.HasFocus() || !CWinClasses::IsRichEditControl(hwnd))
		return;

	CHARRANGE cr = { 0 };
	::SendMessage(hwnd, EM_EXGETSEL, 0, (LPARAM)&cr);

	int nLine = (int)::SendMessage(hwnd, EM_EXLINEFROMCHAR, 0, cr.cpMin);
	int nLineStart = (int)::SendMessage(hwnd, EM_LINEINDEX, nLine, 0);

	if ((nLine < 0) || (nLineStart < 0))
		return;

	int nColumn = (cr.cpMin - nLineStart);

	CWnd* pParent = GetParent();

	if (pParent && pParent->GetSafeHwnd())
		pParent->SendMessage(WM_ICC_CARETCHANGE, (WPARAM)(nLine + 1), (LPARAM)(nColumn + 1));
}

BOOL CTDLCommentsCtrl::UpdateControlFormat()
{
	ASSERT(GetSafeHwnd());

	CONTENTFORMAT cf;
	m_cbCommentsFmt.GetSelectedFormat(cf);

	return UpdateControlFormat(cf);
}

BOOL CTDLCommentsCtrl::UpdateControlFormat(const CONTENTFORMAT& cfNew)
{
	CAutoFlag af(m_bUpdatingFormat, TRUE);

	ASSERT(m_pMgrContent && (m_pMgrContent->FindContent(cfNew) != -1));
	ASSERT(GetSafeHwnd());

	CONTENTFORMAT cfOld = m_ctrlComments.GetContentFormat();

	// save outgoing content prefs 
	if (!cfOld.IsEmpty() && (cfNew != cfOld))
		SavePreferences();

	if (cfNew == cfOld)
		return FALSE;

	CRect rComments;
	CalcCommentsCtrlRect(rComments);

	DWORD dwStyle = (WS_VISIBLE | WS_TABSTOP | WS_CHILD | WS_CLIPSIBLINGS); 

	if (!m_pMgrContent->CreateContentControl(cfNew, m_ctrlComments, 
		IDC_CTRL, dwStyle, WS_EX_CLIENTEDGE, rComments, *this))
	{
		return FALSE;
	}

	if (CThemed::IsAppThemed())
		m_ctrlComments.SetUITheme(m_theme);
	
	if (m_hContentFont)
		m_ctrlComments.SetContentFont(m_hContentFont);

	m_ctrlComments.SetReadOnly(m_bReadOnlyComments);

	if (CWinClasses::IsEditControl(m_ctrlComments))
		m_mgrPrompts.SetEditPrompt(m_ctrlComments, m_sCommentsPrompt);
	
	LoadPreferences(FALSE);

	return TRUE;
}

void CTDLCommentsCtrl::CalcCommentsCtrlRect(CRect& rCtrl, int cx, int cy) const
{
	ASSERT(GetSafeHwnd());

	if ((cx == 0) || (cy == 0))
		GetClientRect(rCtrl);
	else
		rCtrl.SetRect(0, 0, cx, cy);

	int nTop = 0;
	const int nGap = CDlgUnits(this).ToPixelsY(2);

	if (m_bShowFormatCombo)
	{
		CRect rCombo = GetCtrlRect(IDC_COMBO);
		nTop = (rCombo.bottom + nGap);
	}

	if (m_bShowToolbar && m_toolbar.GetSafeHwnd() && (m_toolbar.GetStyle() & WS_VISIBLE))
		nTop += (m_toolbar.GetHeight() + nGap);

	rCtrl.top = nTop;
}

LRESULT CTDLCommentsCtrl::OnCommentsChange(WPARAM wParam, LPARAM lParam)
{
	if (!m_ctrlComments.IsSettingContent())
	{
		// An edit means there is no going back
		m_cfLastCustom.Empty();
		m_LastCustomComments.Empty();

		if (IsPreviewActive())
			RefreshPreview();

		// Forward to parent
		return GetParent()->SendMessage(WM_ICC_CONTENTCHANGE, wParam, lParam);
	}

	// else
	return 0L;
}

LRESULT CTDLCommentsCtrl::OnCommentsDoHelp(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_DOHELP, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsKillFocus(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_KILLFOCUS, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsWantSpellCheck(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_WANTSPELLCHECK, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsGetClipboard(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_GETCLIPBOARD, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsHasClipboard(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_HASCLIPBOARD, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsTaskLink(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_TASKLINK, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsFailedLink(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_FAILEDLINK, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsGetTooltip(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_GETLINKTOOLTIP, wParam, lParam);
}

LRESULT CTDLCommentsCtrl::OnCommentsGetAttributeList(WPARAM wParam, LPARAM lParam)
{
	// Forward to parent
	return GetParent()->SendMessage(WM_ICC_GETATTRIBUTELIST, wParam, lParam);
}

void CTDLCommentsCtrl::SetUITheme(const CUIThemeFile& theme)
{
	ASSERT(GetSafeHwnd());

	const BOOL bToolbarChanged = ((m_theme.crAppBackLight != theme.crAppBackLight) ||
								  (m_theme.crToolbarHot != theme.crToolbarHot));
	m_theme = theme;

	if (m_bShowLabel)
	{
		GraphicsMisc::VerifyDeleteObject(m_brBack);

		if (m_theme.crAppBackLight != CLR_NONE)
			m_brBack.CreateSolidBrush(m_theme.crAppBackLight);
	}

	m_ctrlComments.SetUITheme(m_theme);

	if (m_bShowToolbar && m_toolbar.GetSafeHwnd() && bToolbarChanged)
		RecreateSimpleTextToolbar();

	if (m_preview.GetSafeHwnd())
	{
		m_preview.SetUITheme(m_theme);

		if (IsPreviewActive())
			RefreshPreview();
	}

	Invalidate();
}

BOOL CTDLCommentsCtrl::GetContent(CString& sTextContent, CBinaryData& customContent) const
{
	int nTextLen = m_ctrlComments.GetTextContent(sTextContent);
	int nCustLen = m_ctrlComments.GetContent(customContent);

	if ((nTextLen < 0) || (nCustLen < 0))
	{
		sTextContent.Empty();
		customContent.Empty();

		return -1;
	}

	// else
	return (nTextLen > 0) || (nCustLen > 0);
}

BOOL CTDLCommentsCtrl::SetContent(const CString& sTextContent, const CBinaryData& customContent, BOOL bResetSelection)
{
	BOOL bSet = (!customContent.IsEmpty() && m_ctrlComments.SetContent(customContent, bResetSelection));

	if (!bSet)
		bSet = m_ctrlComments.SetTextContent(sTextContent, bResetSelection);

	if (bSet)
	{
		// An edit means there is no going back
		m_cfLastCustom.Empty();
		m_LastCustomComments.Empty();

		if (IsPreviewActive())
			RefreshPreview();

		m_preview.ResetZoom();
	}

	return bSet;
}

BOOL CTDLCommentsCtrl::InsertTextContent(LPCWSTR szContent, BOOL bAtEnd)
{
	const BOOL bOK = m_ctrlComments.InsertTextContent(szContent, bAtEnd);

	if (bOK && IsPreviewActive())
		RefreshPreview();

	return bOK;
}

void CTDLCommentsCtrl::ClearContent()
{
	m_ctrlComments.SetTextContent(_T(""), FALSE);

	if (IsPreviewActive())
		RefreshPreview();

	m_preview.ResetZoom();
}

BOOL CTDLCommentsCtrl::IsSimpleTextContent() const
{
	if (!m_pMgrContent || !m_ctrlComments.GetSafeHwnd())
		return FALSE;

	return m_ctrlComments.IsFormat(m_pMgrContent->GetSimpleTextContentFormat());
}

BOOL CTDLCommentsCtrl::IsWordWrap() const
{
	if (!IsSimpleTextContent())
		return TRUE; // rich text controls always wrap

	return (::SendMessage(m_ctrlComments.GetSafeHwnd(), WM_GETWORDWRAP, 0, 0) != 0);
}

void CTDLCommentsCtrl::SetWordWrap(BOOL bWrap)
{
	if (IsSimpleTextContent())
		m_ctrlComments.SendMessage(WM_SETWORDWRAP, bWrap, (LPARAM)m_ctrlComments.GetSafeHwnd());
}

BOOL CTDLCommentsCtrl::IsShowAllChars() const
{
	if (!IsSimpleTextContent())
		return FALSE;

	return (::SendMessage(m_ctrlComments.GetSafeHwnd(), WM_GETSHOWALLCHARS, 0, 0) != 0);
}

void CTDLCommentsCtrl::SetShowAllChars(BOOL bShow)
{
	if (IsSimpleTextContent())
		m_ctrlComments.SendMessage(WM_SETSHOWALLCHARS, bShow, (LPARAM)m_ctrlComments.GetSafeHwnd());
}

BOOL CTDLCommentsCtrl::FindReplaceAll(LPCTSTR szFind, LPCTSTR szReplace, BOOL bCaseSensitive, BOOL bWholeWord)
{
	return m_ctrlComments.FindReplaceAll(szFind, szReplace, bCaseSensitive, bWholeWord);
}

BOOL CTDLCommentsCtrl::FindText(LPCTSTR szFind, BOOL bCaseSensitive, BOOL bWholeWord)
{
	if (!szFind || !*szFind)
		return FALSE;

	// If the search has no quotes first try the whole string as a phrase
	if ((_tcschr(szFind, _T('\"')) == NULL) && FindTextEx(szFind, bCaseSensitive, bWholeWord))
		return TRUE;

	// Otherwise parse it into terms (quoted phrases stay intact) and
	// highlight the first term that matches
	CStringArray aTerms;

	if (Misc::ParseSearchString(szFind, aTerms) == 0)
		return FALSE;

	for (int nTerm = 0; nTerm < aTerms.GetSize(); nTerm++)
	{
		if (FindTextEx(aTerms[nTerm], bCaseSensitive, bWholeWord))
			return TRUE;
	}

	return FALSE;
}

BOOL CTDLCommentsCtrl::FindTextEx(LPCTSTR szFind, BOOL bCaseSensitive, BOOL bWholeWord)
{
	HWND hwnd = m_ctrlComments.GetSafeHwnd();

	if (!hwnd || !szFind || !*szFind)
		return FALSE;

	FINDTEXTEXW ft = { 0 };
	ft.chrg.cpMin = 0;
	ft.chrg.cpMax = -1;
	ft.lpstrText = (LPWSTR)szFind;

	DWORD dwFlags = FR_DOWN;

	if (bCaseSensitive)
		dwFlags |= FR_MATCHCASE;

	if (bWholeWord)
		dwFlags |= FR_WHOLEWORD;

	if (::SendMessage(hwnd, EM_FINDTEXTEXW, dwFlags, (LPARAM)&ft) == -1)
		return FALSE;

	// Keep the selection visible even though the Quick Find combo
	// retains the focus and make sure the match is scrolled into view
	::SendMessage(hwnd, EM_HIDESELECTION, FALSE, FALSE);
	::SendMessage(hwnd, EM_SETSEL, ft.chrgText.cpMin, ft.chrgText.cpMax);
	::SendMessage(hwnd, EM_SCROLLCARET, 0, 0);

	return TRUE;
}

BOOL CTDLCommentsCtrl::GetSelectedFormat(CONTENTFORMAT& cf) const
{
	return (m_cbCommentsFmt.GetSelectedFormat(cf) != CB_ERR);
}

BOOL CTDLCommentsCtrl::SetSelectedFormat(const CONTENTFORMAT& cf)
{
	CONTENTFORMAT cfSel;
	m_cbCommentsFmt.GetSelectedFormat(cfSel);

	if (m_ctrlComments.GetSafeHwnd() && (cf == cfSel))
		return TRUE;

	if (m_cbCommentsFmt.SetSelectedFormat(cf) == CB_ERR)
	{
		// If multiple formats or an unknown format
		// use simple text as a fallback
		UpdateControlFormat(m_pMgrContent->GetSimpleTextContentFormat());
		return FALSE;
	}

	// else
	UpdateControlFormat(cf);
	return TRUE;
}

BOOL CTDLCommentsCtrl::ChangeSelectedFormat(const CONTENTFORMAT& cf)
{
	CONTENTFORMAT cfSel;

	if ((m_cbCommentsFmt.GetSelectedFormat(cfSel) != CB_ERR) && (cfSel == cf))
		return TRUE;

	if (m_cbCommentsFmt.SetSelectedFormat(cf) == CB_ERR)
		return FALSE;

	OnSelchangeCommentsformat();
	return TRUE;
}

void CTDLCommentsCtrl::SavePreferences() const
{
	CPreferences prefs;
	CString sKey = GetPreferencesKey();

	if (IsSimpleTextContent())
	{
		prefs.WriteProfileInt(sKey, _T("SimpleTextMode"), m_nSimpleTextMode);
		prefs.WriteProfileInt(sKey, _T("MarkdownRawHtml"), m_bMarkdownRawHtml ? 1 : 0);
	}

	m_ctrlComments.SavePreferences(prefs, sKey);
}

void CTDLCommentsCtrl::LoadPreferences(BOOL bAppOnly)
{
	CPreferences prefs;
	CString sKey = GetPreferencesKey();

	m_ctrlComments.LoadPreferences(prefs, sKey, bAppOnly);

	if (!bAppOnly)
	{
		if (IsSimpleTextContent())
		{
			int nMode = prefs.GetProfileInt(sKey, _T("SimpleTextMode"), SIMPLETEXT_MODE_PLAINTEXT);

			if ((nMode != SIMPLETEXT_MODE_PLAINTEXT) && (nMode != SIMPLETEXT_MODE_MARKDOWN))
				nMode = SIMPLETEXT_MODE_PLAINTEXT;

			if ((nMode == SIMPLETEXT_MODE_MARKDOWN) && !IsMarkdownBridgeAvailable())
				nMode = SIMPLETEXT_MODE_PLAINTEXT;

			m_nSimpleTextMode = nMode;
			m_bMarkdownRawHtml = (prefs.GetProfileInt(sKey, _T("MarkdownRawHtml"), 1) != 0);
		}

		UpdateSimpleTextMode(FALSE);
	}
	else if (IsPreviewActive())
	{
		SyncMarkdownStyleCombo();
		RefreshPreview();
	}
	else
	{
		UpdateSimpleTextToolbar();
	}
}

CString CTDLCommentsCtrl::GetPreferencesKey() const
{
	CString sKey;

	if (!m_sPrefsFilePath.IsEmpty())
		sKey.Format(_T("FileStates\\%s"), CPreferences::KeyFromFile(m_sPrefsFilePath));
	else
		sKey = _T("FileStates\\Default");

	return sKey;
}

void CTDLCommentsCtrl::OnDestroy()
{
	SavePreferences();

	if (m_preview.GetSafeHwnd())
		::DestroyWindow(m_preview.GetSafeHwnd());

	m_ctrlComments.Release();

	CRuntimeDlg::OnDestroy();
}

void CTDLCommentsCtrl::OnEnable(BOOL bEnable)
{
	CRuntimeDlg::OnEnable(bEnable);

	m_cbCommentsFmt.EnableWindow(bEnable);
	::EnableWindow(m_ctrlComments, bEnable);

	if (m_toolbar.GetSafeHwnd())
		m_toolbar.EnableWindow(bEnable);

	if (m_cbMarkdownStyle.GetSafeHwnd())
		m_cbMarkdownStyle.EnableWindow(bEnable);

	if (m_preview.GetSafeHwnd())
		m_preview.EnableWindow(bEnable);

	if (bEnable)
		m_ctrlComments.SetReadOnly(m_bReadOnlyComments);
}

void CTDLCommentsCtrl::SetPreferencesFilePath(LPCTSTR szFilePath) 
{ 
	if (!Misc::IsEmpty(szFilePath) && (m_sPrefsFilePath != szFilePath))
	{
		m_sPrefsFilePath = szFilePath; 
		LoadPreferences(FALSE);
	}
}

void CTDLCommentsCtrl::OnSetFocus(CWnd* /*pOldWnd*/)
{
	if (IsPreviewActive() && m_preview.GetSafeHwnd())
		m_preview.SetFocus();
	else
		m_ctrlComments.SetFocus();
}

void CTDLCommentsCtrl::UpdateAppPreferences()
{
	LoadPreferences(TRUE);
}

BOOL CTDLCommentsCtrl::IsCommentsEditable() const
{
	return (!m_bReadOnlyComments && IsWindowEnabled() && ::IsWindowEnabled(m_ctrlComments));
}

BOOL CTDLCommentsCtrl::HasFocus() const
{
	if (m_ctrlComments.HasFocus())
		return TRUE;

	if (m_preview.GetSafeHwnd())
	{
		CWnd* pFocus = CWnd::GetFocus();
		HWND hFocus = (pFocus ? pFocus->GetSafeHwnd() : NULL);

		if (hFocus && ((hFocus == m_preview.GetSafeHwnd()) || m_preview.IsChild(pFocus)))
			return TRUE;
	}

	return FALSE;
}

BOOL CTDLCommentsCtrl::ProcessMessage(MSG* pMsg)
{
	if (IsPreviewActive() && m_preview.GetSafeHwnd() && HasFocus())
	{
		if (pMsg->message == WM_KEYDOWN)
		{
			const BOOL bCtrl = Misc::IsKeyPressed(VK_CONTROL);
			const BOOL bAlt = Misc::IsKeyPressed(VK_MENU);

			if (bCtrl && !bAlt)
			{
				switch (pMsg->wParam)
				{
				case 'c':
				case 'C':
					if (m_preview.HasSelection())
					{
						m_preview.CopySelection();
						return TRUE;
					}
					break;

				case 'a':
				case 'A':
					m_preview.SelectAll();
					return TRUE;
				}
			}
		}

		// Let the browser handle all other keys
		return FALSE;
	}

	return m_ctrlComments.ProcessMessage(pMsg);
}

/////////////////////////////////////////////////////////////////////////////
// Simple Text mode toolbar and Markdown preview

typedef int (*PFNTDLMARKDOWNTOHTML)(LPCWSTR szMarkdown,
									LPCWSTR szBulletPrefixes,
									int bAllowRawHtml,
									LPWSTR szHtml,
									int cchHtml);

typedef int (*PFNTDLMARKDOWNTOHTMLEX)(LPCWSTR szMarkdown,
									  LPCWSTR szBulletPrefixes,
									  int bAllowRawHtml,
									  int nTabWidth,
									  LPWSTR szHtml,
									  int cchHtml);

static HMODULE s_hMarkdownBridge = NULL;
static PFNTDLMARKDOWNTOHTML s_pfnMarkdownToHtml = NULL;
static PFNTDLMARKDOWNTOHTMLEX s_pfnMarkdownToHtmlEx = NULL;
static BOOL s_bMarkdownBridgeTried = FALSE;

static CString GetMarkdownBridgePath()
{
	CString sPath;
	FileMisc::MakePath(sPath, NULL, FileMisc::GetAppFolder(), _T("TDLMarkdownBridge.dll"));
	return sPath;
}

BOOL CTDLCommentsCtrl::IsMarkdownBridgeAvailable() const
{
	return FileMisc::FileExists(GetMarkdownBridgePath());
}

CString CTDLCommentsCtrl::GetBulletPrefixesText() const
{
	const CStringArray& aPrefixes = CTDLSimpleTextContentCtrl::GetBulletPrefixes();
	CString sPrefixes;

	for (int nPrefix = 0; nPrefix < aPrefixes.GetSize(); nPrefix++)
	{
		if (nPrefix > 0)
			sPrefixes += _T('\n');

		sPrefixes += aPrefixes[nPrefix];
	}

	return sPrefixes;
}

BOOL CTDLCommentsCtrl::ConvertMarkdownToHtml(const CString& sMarkdown, CString& sHtml) const
{
	if (!s_pfnMarkdownToHtml && !s_pfnMarkdownToHtmlEx && !s_bMarkdownBridgeTried)
	{
		s_bMarkdownBridgeTried = TRUE;
		s_hMarkdownBridge = ::LoadLibrary(GetMarkdownBridgePath());

		if (s_hMarkdownBridge)
		{
			s_pfnMarkdownToHtmlEx = (PFNTDLMARKDOWNTOHTMLEX)::GetProcAddress(s_hMarkdownBridge, "TDLMarkdownToHtmlEx");
			s_pfnMarkdownToHtml = (PFNTDLMARKDOWNTOHTML)::GetProcAddress(s_hMarkdownBridge, "TDLMarkdownToHtml");

			if (!s_pfnMarkdownToHtml && !s_pfnMarkdownToHtmlEx)
			{
				::FreeLibrary(s_hMarkdownBridge);
				s_hMarkdownBridge = NULL;
			}
		}
	}

	if (!s_pfnMarkdownToHtml && !s_pfnMarkdownToHtmlEx)
		return FALSE;

	const CString sPrefixes = GetBulletPrefixesText();
	const int nTabWidth = CTDLSimpleTextContentCtrl::GetTabSize();

	auto ConvertToHtml = [&](LPCWSTR szMarkdown, LPWSTR szHtml, int cchHtml) -> int
	{
		if (s_pfnMarkdownToHtmlEx)
			return s_pfnMarkdownToHtmlEx(szMarkdown, sPrefixes, m_bMarkdownRawHtml, nTabWidth, szHtml, cchHtml);

		return s_pfnMarkdownToHtml(szMarkdown, sPrefixes, m_bMarkdownRawHtml, szHtml, cchHtml);
	};

	const int nRequired = ConvertToHtml(sMarkdown, NULL, 0);

	if ((nRequired <= 0) || (nRequired > (64 * 1024 * 1024)))
		return FALSE;

	CString sOut;
	LPTSTR szOut = sOut.GetBuffer(nRequired);
	const int nResult = ConvertToHtml(sMarkdown, szOut, nRequired);
	sOut.ReleaseBuffer(nResult > 0 ? (nResult - 1) : 0);

	if (nResult <= 0)
		return FALSE;

	sHtml = sOut;
	return TRUE;
}

BOOL CTDLCommentsCtrl::EnsurePreviewCtrl()
{
	if (m_preview.GetSafeHwnd())
		return TRUE;

	if (!IsMarkdownBridgeAvailable())
		return FALSE;

	CRect rComments;
	CalcCommentsCtrlRect(rComments);

	if (!m_preview.Create(this, rComments))
		return FALSE;

	m_preview.SetUITheme(m_theme);
	m_preview.SetContentFont(m_hContentFont);
	return TRUE;
}

void CTDLCommentsCtrl::RefreshPreview()
{
	if (!IsSimpleTextContent() || !m_preview.GetSafeHwnd())
		return;

	CString sMarkdown;
	m_ctrlComments.GetTextContent(sMarkdown);

	CString sHtml;

	if (!ConvertMarkdownToHtml(sMarkdown, sHtml))
		sHtml.Empty();

	m_preview.SetHtml(sHtml);
}

void CTDLCommentsCtrl::InitSimpleTextToolbar()
{
	if (!m_bShowToolbar || m_toolbar.GetSafeHwnd())
		return;

	if (!m_toolbar.CreateEx(this, (TBSTYLE_FLAT | TBSTYLE_WRAPABLE),
							(WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | CBRS_ALIGN_TOP | CBRS_TOOLTIPS)))
		return;

	m_toolbar.SetBackgroundColor(m_theme.crAppBackLight);
	m_toolbar.SetHotColor(m_theme.crToolbarHot);

	if (!CTDLToolbarBuilder::Build(m_toolbar, GetSimpleTextToolbarSpec()))
	{
		m_toolbar.DestroyWindow();
		return;
	}

	static const UINT CHECK_CMDS[] =
	{
		ID_COMMENTS_MODE_PLAINTEXT,
		ID_COMMENTS_MODE_MARKDOWN,
		ID_COMMENTS_MARKDOWN_RAWHTML,
		ID_COMMENTS_WORDWRAP,
		ID_COMMENTS_SHOWALLCHARS,
	};

	for (int nItem = 0; nItem < _countof(CHECK_CMDS); nItem++)
	{
		const int nIndex = m_toolbar.CommandToIndex(CHECK_CMDS[nItem]);

		if (nIndex >= 0)
			m_toolbar.SetButtonStyle(nIndex, TBBS_CHECKBOX);
	}

	if (m_pMgrShortcuts)
		m_tbHelper.Initialize(&m_toolbar, m_pMgrShortcuts);

	m_nStyleComboItem = -1;
	m_nOptionsSepItem = -1;
	m_bEditorToolsVisible = FALSE;
	m_bRawHtmlToolVisible = FALSE;

	const int nMode = m_toolbar.CommandToIndex(ID_COMMENTS_MODE_MARKDOWN);

	if ((nMode >= 0) && m_toolbar.IsItemSeparator(nMode + 1))
		m_nOptionsSepItem = (nMode + 1);

	const int nRawHtml = m_toolbar.CommandToIndex(ID_COMMENTS_MARKDOWN_RAWHTML);
	const int nWordWrap = m_toolbar.CommandToIndex(ID_COMMENTS_WORDWRAP);
	const int nShowAllChars = m_toolbar.CommandToIndex(ID_COMMENTS_SHOWALLCHARS);

	if ((nRawHtml >= 0) && m_toolbar.GetToolBarCtrl().GetButton(nRawHtml, &m_tbbRawHtml))
		m_bRawHtmlToolVisible = TRUE;

	if ((nWordWrap >= 0) && (nShowAllChars >= 0) &&
		m_toolbar.GetToolBarCtrl().GetButton(nWordWrap, &m_tbbWordWrap) &&
		m_toolbar.GetToolBarCtrl().GetButton(nShowAllChars, &m_tbbShowAllChars))
	{
		m_bEditorToolsVisible = TRUE;
	}

	CRect rCombo(0, 0,
				 GraphicsMisc::ScaleByDPIFactor(140),
				 GraphicsMisc::ScaleByDPIFactor(200));

	if (m_cbMarkdownStyle.Create((WS_CHILD | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_HASSTRINGS | WS_TABSTOP),
								 rCombo, &m_toolbar, IDC_MARKDOWNSTYLE))
	{
		CFont* pFont = CWnd::GetFont();

		if (!pFont)
			pFont = m_toolbar.CWnd::GetFont();

		if (pFont)
			m_cbMarkdownStyle.SetFont(pFont);

		m_cbMarkdownStyle.RefreshStyles();
		m_cbMarkdownStyle.SetStyleFile(CTDLMarkdownPreviewCtrl::GetCurrentStyleFile());
		m_cbMarkdownStyle.ShowWindow(SW_HIDE);
	}

	m_toolbar.ShowWindow(SW_HIDE);
}

void CTDLCommentsCtrl::RecreateSimpleTextToolbar()
{
	if (!m_bShowToolbar)
		return;

	BOOL bVisible = (m_toolbar.GetSafeHwnd() && (m_toolbar.GetStyle() & WS_VISIBLE));

	if (m_cbMarkdownStyle.GetSafeHwnd())
		m_cbMarkdownStyle.DestroyWindow();

	m_nStyleComboItem = -1;
	m_nOptionsSepItem = -1;
	m_bEditorToolsVisible = FALSE;
	m_bRawHtmlToolVisible = FALSE;

	if (m_toolbar.GetSafeHwnd())
	{
		m_tbHelper.Release();
		m_toolbar.DestroyWindow();
	}

	InitSimpleTextToolbar();

	if (m_toolbar.GetSafeHwnd() && bVisible && IsSimpleTextContent())
	{
		m_toolbar.ShowWindow(SW_SHOW);
		m_toolbar.RefreshButtonStates(TRUE);
	}

	UpdateMarkdownStyleCombo(IsSimpleTextContent());
	LayoutComments();
}

void CTDLCommentsCtrl::UpdateSimpleTextToolbar()
{
	if (!m_bShowToolbar)
		return;

	if (!m_toolbar.GetSafeHwnd())
		InitSimpleTextToolbar();

	if (!m_toolbar.GetSafeHwnd())
		return;

	const BOOL bShow = IsSimpleTextContent();

	m_toolbar.ShowWindow(bShow ? SW_SHOW : SW_HIDE);

	if (bShow)
		m_toolbar.RefreshButtonStates(TRUE);

	UpdateMarkdownStyleCombo(bShow);
	LayoutComments();
}

void CTDLCommentsCtrl::UpdateSimpleTextToolbarItems(BOOL bShowEditorTools)
{
	if (!m_toolbar.GetSafeHwnd() || (m_nOptionsSepItem < 0) || (bShowEditorTools == m_bEditorToolsVisible))
		return;

	if (bShowEditorTools)
	{
		CToolBarCtrl& tb = m_toolbar.GetToolBarCtrl();
		const int nPos = (m_nOptionsSepItem + 1);

		if (tb.InsertButton(nPos, &m_tbbWordWrap) &&
			tb.InsertButton((nPos + 1), &m_tbbShowAllChars))
		{
			m_bEditorToolsVisible = TRUE;
			m_toolbar.RefreshButtonStates(TRUE);
		}
	}
	else
	{
		int nShowAll = m_toolbar.CommandToIndex(ID_COMMENTS_SHOWALLCHARS);
		int nWordWrap = m_toolbar.CommandToIndex(ID_COMMENTS_WORDWRAP);

		if (nShowAll >= 0)
			m_toolbar.DeleteItem(nShowAll);

		if (nWordWrap >= 0)
			m_toolbar.DeleteItem(nWordWrap);

		m_bEditorToolsVisible = FALSE;
	}
}

void CTDLCommentsCtrl::UpdateMarkdownStyleComboWidth()
{
	if ((m_nStyleComboItem < 0) || !m_toolbar.GetSafeHwnd() ||
		!m_cbMarkdownStyle.GetSafeHwnd() || !(m_cbMarkdownStyle.GetStyle() & WS_VISIBLE))
	{
		return;
	}

	m_toolbar.SetItemWidth(m_nStyleComboItem, GraphicsMisc::ScaleByDPIFactor(140));
}

void CTDLCommentsCtrl::UpdateMarkdownRawHtmlTool(BOOL bShow)
{
	if (!m_toolbar.GetSafeHwnd() || !m_tbbRawHtml.idCommand || (m_nOptionsSepItem < 0) ||
		(bShow == m_bRawHtmlToolVisible))
	{
		return;
	}

	if (bShow)
	{
		const int nPos = ((m_nStyleComboItem >= 0) ? (m_nStyleComboItem + 1) : (m_nOptionsSepItem + 1));

		if (m_toolbar.GetToolBarCtrl().InsertButton(nPos, &m_tbbRawHtml))
		{
			m_bRawHtmlToolVisible = TRUE;
			m_toolbar.RefreshButtonStates(TRUE);
		}
	}
	else
	{
		const int nRawHtml = m_toolbar.CommandToIndex(ID_COMMENTS_MARKDOWN_RAWHTML);

		if (nRawHtml >= 0)
			m_toolbar.DeleteItem(nRawHtml);

		m_bRawHtmlToolVisible = FALSE;
	}
}

void CTDLCommentsCtrl::UpdateMarkdownStyleCombo(BOOL bShow)
{
	if (!m_toolbar.GetSafeHwnd())
		return;

	const BOOL bPreview = IsPreviewActive();
	BOOL bShowCombo = (bShow && bPreview && m_cbMarkdownStyle.GetSafeHwnd());

	if (bShowCombo)
	{
		UpdateSimpleTextToolbarItems(FALSE);

		if ((m_nStyleComboItem < 0) && (m_nOptionsSepItem >= 0))
		{
			const int nPos = (m_nOptionsSepItem + 1);
			TBBUTTON tbb = { I_IMAGENONE, ID_MARKDOWNSTYLEPLACEHOLDER, TBSTATE_ENABLED, TBSTYLE_BUTTON, 0, 0, (UINT)-1 };

			if (m_toolbar.GetToolBarCtrl().InsertButton(nPos, &tbb))
				m_nStyleComboItem = nPos;
		}

		if (m_nStyleComboItem >= 0)
		{
			if (!m_toolbar.SetItemWidth(m_nStyleComboItem, GraphicsMisc::ScaleByDPIFactor(140)))
				bShowCombo = FALSE;
		}
		else
		{
			bShowCombo = FALSE;
		}
	}

	if (!bShowCombo)
	{
		if (m_nStyleComboItem >= 0)
		{
			m_toolbar.DeleteItem(m_nStyleComboItem);
			m_nStyleComboItem = -1;
		}

		UpdateMarkdownRawHtmlTool(FALSE);
	}
	else
	{
		UpdateMarkdownRawHtmlTool(TRUE);
	}

	if (m_cbMarkdownStyle.GetSafeHwnd())
	{
		if (bShowCombo)
		{
			SyncMarkdownStyleCombo();
			m_cbMarkdownStyle.ShowWindow(SW_SHOW);
		}
		else
		{
			m_cbMarkdownStyle.ShowWindow(SW_HIDE);
		}
	}

	if (!bShowCombo)
		UpdateSimpleTextToolbarItems(bShow && !bPreview);
}

void CTDLCommentsCtrl::LayoutMarkdownStyleCombo()
{
	if (!m_toolbar.GetSafeHwnd() || !m_cbMarkdownStyle.GetSafeHwnd() || (m_nStyleComboItem < 0))
		return;

	if (!(m_cbMarkdownStyle.GetStyle() & WS_VISIBLE))
		return;

	CRect rItem;
	m_toolbar.GetItemRect(m_nStyleComboItem, rItem);

	if (rItem.Width() <= 0)
		return;

	const int nOffset = GraphicsMisc::ScaleByDPIFactor(1);
	CRect rCombo(rItem.left, rItem.top + nOffset,
				 rItem.right, rItem.top + nOffset + GraphicsMisc::ScaleByDPIFactor(200));

	m_cbMarkdownStyle.MoveWindow(rCombo, TRUE);
}

void CTDLCommentsCtrl::SyncMarkdownStyleCombo()
{
	if (m_cbMarkdownStyle.GetSafeHwnd())
		m_cbMarkdownStyle.SetStyleFile(CTDLMarkdownPreviewCtrl::GetCurrentStyleFile());
}

void CTDLCommentsCtrl::SetMarkdownStyleFile(LPCTSTR szStyleFile)
{
	CString sStyleKey(CTDLMarkdownPreviewCtrl::GetStyleFileKey(szStyleFile));

	if (sStyleKey.IsEmpty())
		sStyleKey = CTDLMarkdownPreviewCtrl::GetDefaultStyleFile();

	CPreferences prefs;
	prefs.WriteProfileString(_T("Preferences"), _T("MarkdownStyleFile"), sStyleKey);

	if (CPreferences::UsesIni())
		CPreferences::Save();

	CString sError;

	if (!CTDLMarkdownPreviewCtrl::ReloadStyleFile(sStyleKey, sError))
	{
		AfxMessageBox(sError, (MB_OK | MB_ICONWARNING));
		SyncMarkdownStyleCombo();
	}
}

void CTDLCommentsCtrl::OnSelchangeMarkdownStyle()
{
	CString sStyleFile(m_cbMarkdownStyle.GetStyleFile());

	if (!sStyleFile.IsEmpty())
		SetMarkdownStyleFile(sStyleFile);
}

void CTDLCommentsCtrl::SetSimpleTextMode(int nMode)
{
	if (!IsSimpleTextContent())
		return;

	if ((nMode != SIMPLETEXT_MODE_PLAINTEXT) && (nMode != SIMPLETEXT_MODE_MARKDOWN))
		return;

	if ((nMode == SIMPLETEXT_MODE_MARKDOWN) && !IsMarkdownBridgeAvailable())
		return;

	if (m_nSimpleTextMode == nMode)
	{
		UpdateSimpleTextMode(FALSE);
		return;
	}

	const BOOL bFocusComments = HasFocus();

	m_nSimpleTextMode = nMode;
	UpdateSimpleTextMode(bFocusComments);
}

void CTDLCommentsCtrl::ShowPreviewBeforeHidingEditor()
{
	HWND hPreview = m_preview.GetSafeHwnd();
	HWND hEditor = m_ctrlComments.GetSafeHwnd();

	if (hPreview)
	{
		::SetWindowPos(hPreview, HWND_TOP, 0, 0, 0, 0,
					   (SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE));
		::ShowWindow(hPreview, SW_SHOW);
		::RedrawWindow(hPreview, NULL, NULL,
					   (RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW));
	}

	if (hEditor)
		::ShowWindow(hEditor, SW_HIDE);
}

void CTDLCommentsCtrl::RestoreFocusIfPreviewStole(HWND hwndPrevFocus)
{
	HWND hPreview = m_preview.GetSafeHwnd();
	HWND hFocus = ::GetFocus();

	if (!hPreview || !hFocus || !hwndPrevFocus || !::IsWindow(hwndPrevFocus))
		return;

	if ((hwndPrevFocus == hPreview) || ::IsChild(hPreview, hwndPrevFocus))
		return;

	if ((hFocus == hPreview) || ::IsChild(hPreview, hFocus))
		::SetFocus(hwndPrevFocus);
}

void CTDLCommentsCtrl::UpdateSimpleTextMode(BOOL bFocusActive)
{
	if (!GetSafeHwnd())
		return;

	const HWND hPrevFocus = ::GetFocus();
	const BOOL bSimple = IsSimpleTextContent();
	BOOL bMarkdown = (bSimple && (m_nSimpleTextMode == SIMPLETEXT_MODE_MARKDOWN) && IsMarkdownBridgeAvailable());

	if (bMarkdown && !EnsurePreviewCtrl())
		bMarkdown = FALSE;

	HWND hEditor = m_ctrlComments.GetSafeHwnd();
	HWND hPreview = m_preview.GetSafeHwnd();

	m_bPreviewActive = bMarkdown;

	if (bMarkdown)
	{
		if (hPreview)
		{
			m_preview.SetUITheme(m_theme);
			m_preview.SetContentFont(m_hContentFont);
		}

		UpdateSimpleTextToolbar();
		LayoutComments();

		// The browser only completes its initial about:blank navigation while
		// visible, so expose it behind the editor until it is ready to paint
		if (hPreview && !m_preview.IsDocumentReady())
		{
			if (hEditor)
			{
				::SetWindowPos(hEditor, HWND_TOP, 0, 0, 0, 0,
							   (SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE));
			}

			::ShowWindow(hPreview, SW_SHOW);
		}

		BOOL bShowPreview = FALSE;

		if (hPreview)
		{
			RefreshPreview();
			bShowPreview = m_preview.IsDocumentReady();
		}

		if (bShowPreview)
		{
			m_bPendingPreviewShow = FALSE;
			m_bPendingPreviewFocus = FALSE;
			m_hwndPendingPrevFocus = NULL;
			ShowPreviewBeforeHidingEditor();

			if (!bFocusActive)
				RestoreFocusIfPreviewStole(hPrevFocus);
		}
		else
		{
			m_bPendingPreviewShow = TRUE;
			m_bPendingPreviewFocus = (bFocusActive && hPreview);
			m_hwndPendingPrevFocus = (bFocusActive ? NULL : hPrevFocus);

			if (bFocusActive && hEditor)
			{
				m_ctrlComments.SetFocus();
			}
			else if (hPreview && hPrevFocus && (hPrevFocus != hPreview))
			{
				// The browser also needs focus to activate and complete its
				// initial navigation, so focus it briefly and restore
				m_preview.SetFocus();

				if (::IsWindow(hPrevFocus))
					::SetFocus(hPrevFocus);
			}

			return;
		}
	}
	else
	{
		m_bPendingPreviewShow = FALSE;
		m_bPendingPreviewFocus = FALSE;
		m_hwndPendingPrevFocus = NULL;

		if (hEditor)
			::ShowWindow(hEditor, SW_SHOW);

		if (hPreview)
			::ShowWindow(hPreview, SW_HIDE);

		UpdateSimpleTextToolbar();
		LayoutComments();
	}

	if (bFocusActive)
	{
		if (bMarkdown && hPreview)
			m_preview.SetFocus();
		else if (hEditor)
			m_ctrlComments.SetFocus();
	}
}

void CTDLCommentsCtrl::OnSimpleTextModeCmd(UINT nID)
{
	if (!IsSimpleTextContent())
		return;

	switch (nID)
	{
	case ID_COMMENTS_MODE_PLAINTEXT:
		SetSimpleTextMode(SIMPLETEXT_MODE_PLAINTEXT);
		break;

	case ID_COMMENTS_MODE_MARKDOWN:
		SetSimpleTextMode(SIMPLETEXT_MODE_MARKDOWN);
		break;
	}
}

void CTDLCommentsCtrl::OnUpdateSimpleTextMode(CCmdUI* pCmdUI)
{
	const BOOL bSimple = IsSimpleTextContent();
	const BOOL bMarkdown = (bSimple && IsMarkdownBridgeAvailable());

	switch (pCmdUI->m_nID)
	{
	case ID_COMMENTS_MODE_PLAINTEXT:
		pCmdUI->Enable(bSimple);
		pCmdUI->SetCheck((bSimple && (m_nSimpleTextMode != SIMPLETEXT_MODE_MARKDOWN)) ? 1 : 0);
		break;

	case ID_COMMENTS_MODE_MARKDOWN:
		pCmdUI->Enable(bMarkdown);
		pCmdUI->SetCheck(((bMarkdown && (m_nSimpleTextMode == SIMPLETEXT_MODE_MARKDOWN) && IsPreviewActive())) ? 1 : 0);
		break;
	}
}

void CTDLCommentsCtrl::OnCommentsMarkdownRawHtml()
{
	if (!IsSimpleTextContent() || (m_nSimpleTextMode != SIMPLETEXT_MODE_MARKDOWN))
		return;

	m_bMarkdownRawHtml = !m_bMarkdownRawHtml;

	SavePreferences();
	UpdateSimpleTextToolbar();

	if (IsPreviewActive())
		RefreshPreview();
}

void CTDLCommentsCtrl::OnUpdateCommentsMarkdownRawHtml(CCmdUI* pCmdUI)
{
	const BOOL bApplicable = (IsSimpleTextContent() &&
							  (m_nSimpleTextMode == SIMPLETEXT_MODE_MARKDOWN) &&
							  IsMarkdownBridgeAvailable());

	pCmdUI->Enable(bApplicable);
	pCmdUI->SetCheck((bApplicable && m_bMarkdownRawHtml) ? 1 : 0);
}

void CTDLCommentsCtrl::OnCommentsWordWrap()
{
	if (!IsSimpleTextContent() || (m_nSimpleTextMode == SIMPLETEXT_MODE_MARKDOWN))
		return;

	SetWordWrap(!IsWordWrap());
	UpdateSimpleTextToolbar();
}

void CTDLCommentsCtrl::OnCommentsShowAllChars()
{
	if (!IsSimpleTextContent() || (m_nSimpleTextMode == SIMPLETEXT_MODE_MARKDOWN))
		return;

	SetShowAllChars(!IsShowAllChars());
	UpdateSimpleTextToolbar();
}

void CTDLCommentsCtrl::OnUpdateCommentsWordWrap(CCmdUI* pCmdUI)
{
	const BOOL bApplicable = (IsSimpleTextContent() && (m_nSimpleTextMode != SIMPLETEXT_MODE_MARKDOWN));

	pCmdUI->Enable(bApplicable);
	pCmdUI->SetCheck((bApplicable && IsWordWrap()) ? 1 : 0);
}

void CTDLCommentsCtrl::OnUpdateCommentsShowAllChars(CCmdUI* pCmdUI)
{
	const BOOL bApplicable = (IsSimpleTextContent() && (m_nSimpleTextMode != SIMPLETEXT_MODE_MARKDOWN));

	pCmdUI->Enable(bApplicable);
	pCmdUI->SetCheck((bApplicable && IsShowAllChars()) ? 1 : 0);
}

LRESULT CTDLCommentsCtrl::OnSimpleTextStateChange(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
	if (m_toolbar.GetSafeHwnd())
		m_toolbar.RefreshButtonStates(TRUE);

	return 0L;
}

LRESULT CTDLCommentsCtrl::OnSimpleTextStyleChange(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
	SyncMarkdownStyleCombo();

	return 0L;
}

LRESULT CTDLCommentsCtrl::OnPreviewReady(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
	if (IsPreviewActive() && m_bPendingPreviewShow && m_preview.GetSafeHwnd())
	{
		const BOOL bFocus = (m_bPendingPreviewFocus && m_ctrlComments.HasFocus());
		const HWND hwndPrevFocus = m_hwndPendingPrevFocus;

		m_bPendingPreviewShow = FALSE;
		m_bPendingPreviewFocus = FALSE;
		m_hwndPendingPrevFocus = NULL;
		ShowPreviewBeforeHidingEditor();

		if (bFocus)
			m_preview.SetFocus();
		else
			RestoreFocusIfPreviewStole(hwndPrevFocus);
	}

	return 0L;
}
