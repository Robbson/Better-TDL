// PreferencesMarkdownPage.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "PreferencesMarkdownPage.h"
#include "TDLMarkdownPreviewCtrl.h"

#include "..\Interfaces\Preferences.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CPreferencesMarkdownPage property page

CPreferencesMarkdownPage::CPreferencesMarkdownPage()
	:
	CPreferencesPageBase(IDD_PREFMARKDOWN_PAGE),
	m_bDarkModeOverride(TRUE)
{
}

CPreferencesMarkdownPage::~CPreferencesMarkdownPage()
{
}

void CPreferencesMarkdownPage::DoDataExchange(CDataExchange* pDX)
{
	CPreferencesPageBase::DoDataExchange(pDX);

	DDX_Control(pDX, IDC_MARKDOWNCSS, m_cbStyle);
	m_cbStyle.DDX(pDX, m_sStyleFile);
	DDX_Check(pDX, IDC_MARKDOWNDARKOVERRIDE, m_bDarkModeOverride);
}

BEGIN_MESSAGE_MAP(CPreferencesMarkdownPage, CPreferencesPageBase)
END_MESSAGE_MAP()

void CPreferencesMarkdownPage::OnFirstShow()
{
	CPreferencesPageBase::OnFirstShow();

	m_cbStyle.RefreshStyles();

	UpdateData(FALSE);
}

void CPreferencesMarkdownPage::AddSearchText(CStringArray& aText) const
{
	aText.Add(m_sStyleFile);
}

void CPreferencesMarkdownPage::LoadPreferences(const IPreferences* pPrefs, LPCTSTR szKey)
{
	m_sStyleFile = pPrefs->GetProfileString(szKey, _T("MarkdownStyleFile"), _T(""));
	m_sStyleFile = CTDLMarkdownPreviewCtrl::GetStyleFileKey(m_sStyleFile);

	if (m_sStyleFile.IsEmpty())
		m_sStyleFile = CTDLMarkdownPreviewCtrl::GetDefaultStyleFile();

	m_bDarkModeOverride = pPrefs->GetProfileInt(szKey, _T("MarkdownDarkModeOverride"), TRUE);
}

void CPreferencesMarkdownPage::SavePreferences(IPreferences* pPrefs, LPCTSTR szKey) const
{
	CString sStyleFile(CTDLMarkdownPreviewCtrl::GetStyleFileKey(m_sStyleFile));

	if (sStyleFile.IsEmpty())
		sStyleFile = CTDLMarkdownPreviewCtrl::GetDefaultStyleFile();

	pPrefs->WriteProfileString(szKey, _T("MarkdownStyleFile"), sStyleFile);
	pPrefs->WriteProfileInt(szKey, _T("MarkdownDarkModeOverride"), m_bDarkModeOverride);
}
