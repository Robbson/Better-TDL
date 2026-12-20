// PreferencesMarkdownPage.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "PreferencesMarkdownPage.h"
#include "TDLMarkdownPreviewCtrl.h"

#include "..\Shared\FileMisc.h"
#include "..\Interfaces\Preferences.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMarkdownStylesheetEdit

CMarkdownStylesheetEdit::CMarkdownStylesheetEdit()
	:
	CFileEdit(FES_RELATIVEPATHS, _T("CSS Files (*.css)|*.css|All Files (*.*)|*.*||"))
{
	AddButton(ID_RELOADSTYLESHEETBTN, _T("\u21BB"), _T("Reload stylesheet"), EE_BTNWIDTH_CALCULATE, _T("Segoe UI Symbol"));
	SetButtonTip(FEBTN_BROWSE, _T("Browse for stylesheet"));
	SetButtonTip(ID_RELOADSTYLESHEETBTN, _T("Reload stylesheet"));
}

CMarkdownStylesheetEdit::~CMarkdownStylesheetEdit()
{
}

void CMarkdownStylesheetEdit::OnBtnClick(UINT nID)
{
	if (nID == ID_RELOADSTYLESHEETBTN)
	{
		CString sPath;
		GetWindowText(sPath);
		sPath.Trim();

		if (sPath.IsEmpty())
		{
			AfxMessageBox(_T("Please specify a stylesheet file."), (MB_OK | MB_ICONINFORMATION));
			return;
		}

		CWaitCursor wait;
		CString sError;

		if (!CTDLMarkdownPreviewCtrl::ReloadStyleFile(sPath, sError))
			AfxMessageBox(sError, (MB_OK | MB_ICONWARNING));

		return;
	}

	CFileEdit::OnBtnClick(nID);
}

/////////////////////////////////////////////////////////////////////////////
// CPreferencesMarkdownPage property page

CPreferencesMarkdownPage::CPreferencesMarkdownPage()
	:
	CPreferencesPageBase(IDD_PREFMARKDOWN_PAGE),
	m_bSettingText(FALSE)
{
}

CPreferencesMarkdownPage::~CPreferencesMarkdownPage()
{
}

void CPreferencesMarkdownPage::DoDataExchange(CDataExchange* pDX)
{
	CPreferencesPageBase::DoDataExchange(pDX);

	DDX_Control(pDX, IDC_MARKDOWNCSS, m_eStyleFile);
	DDX_Text(pDX, IDC_MARKDOWNCSS, m_sStyleFile);
}

BEGIN_MESSAGE_MAP(CPreferencesMarkdownPage, CPreferencesPageBase)
	ON_EN_CHANGE(IDC_MARKDOWNCSS, OnChangeStyleFile)
END_MESSAGE_MAP()

void CPreferencesMarkdownPage::OnFirstShow()
{
	CPreferencesPageBase::OnFirstShow();

	m_eStyleFile.SetCurrentFolder(FileMisc::GetAppFolder());

	m_bSettingText = TRUE;
	UpdateData(FALSE);
	m_bSettingText = FALSE;
}

void CPreferencesMarkdownPage::AddSearchText(CStringArray& aText) const
{
	aText.Add(m_sStyleFile);
}

void CPreferencesMarkdownPage::LoadPreferences(const IPreferences* pPrefs, LPCTSTR szKey)
{
	m_sStyleFile = pPrefs->GetProfileString(szKey, _T("MarkdownStyleFile"), _T(""));

	if (m_sStyleFile.IsEmpty())
		m_sStyleFile = CTDLMarkdownPreviewCtrl::GetDefaultStyleFile();
}

void CPreferencesMarkdownPage::SavePreferences(IPreferences* pPrefs, LPCTSTR szKey) const
{
	CString sStyleFile(m_sStyleFile);
	sStyleFile.Trim();

	if (sStyleFile.IsEmpty())
		sStyleFile = CTDLMarkdownPreviewCtrl::GetDefaultStyleFile();

	pPrefs->WriteProfileString(szKey, _T("MarkdownStyleFile"), sStyleFile);
}

void CPreferencesMarkdownPage::OnChangeStyleFile()
{
	if (!m_bSettingText)
		CPreferencesPageBase::OnControlChange();
}
