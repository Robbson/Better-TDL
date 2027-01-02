// PreferencesUIFontsPage.cpp : implementation file
//

#include "stdafx.h"
#include "resource.h"
#include "PreferencesUIFontsPage.h"

#include "..\shared\dialoghelper.h"
#include "..\shared\enstring.h"
#include "..\shared\localizer.h"
#include "..\shared\graphicsmisc.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////

const int DEFFONTSIZE = 8;

/////////////////////////////////////////////////////////////////////////////
// CPreferencesUIFontsPage property page

CPreferencesUIFontsPage::CPreferencesUIFontsPage()
	:
	CPreferencesPageBase(IDD_PREFUIFONTS_PAGE)
{
}

CPreferencesUIFontsPage::~CPreferencesUIFontsPage()
{
}

void CPreferencesUIFontsPage::DoDataExchange(CDataExchange* pDX)
{
	CPreferencesPageBase::DoDataExchange(pDX);

	DDX_Check(pDX, IDC_SPECIFYTREEFONT, m_bSpecifyTreeFont);
	DDX_Check(pDX, IDC_SPECIFYCOMMENTSFONT, m_bSpecifyCommentsFont);
	DDX_Check(pDX, IDC_COMMENTSUSETREEFONT, m_bCommentsUseTreeFont);
	DDX_Check(pDX, IDC_REMINDERSUSETREEFONT, m_bRemindersUseTreeFont);
	DDX_Check(pDX, IDC_FINDTASKSUSETREEFONT, m_bFindTasksUseTreeFont);
	DDX_Control(pDX, IDC_TREEFONTSIZE, m_cbTreeFontSize);
	DDX_Control(pDX, IDC_TREEFONTLIST, m_cbTreeFonts);
	DDX_Control(pDX, IDC_COMMENTSFONTSIZE, m_cbCommentsFontSize);
	DDX_Control(pDX, IDC_COMMENTSFONTLIST, m_cbCommentsFonts);

	CDialogHelper::DDX_CBValue(pDX, m_cbTreeFontSize, m_nTreeFontSize, 9);
	CDialogHelper::DDX_CBValue(pDX, m_cbCommentsFontSize, m_nCommentsFontSize, 9);

	m_cbTreeFonts.DDX(pDX, m_sTreeFont);
	m_cbCommentsFonts.DDX(pDX, m_sCommentsFont);
}

BEGIN_MESSAGE_MAP(CPreferencesUIFontsPage, CPreferencesPageBase)
	ON_BN_CLICKED(IDC_COMMENTSUSETREEFONT, OnCommentsusetreefont)
	ON_BN_CLICKED(IDC_SPECIFYCOMMENTSFONT, OnSpecifycommentsfont)
	ON_CBN_SELCHANGE(IDC_COMMENTSFONTLIST, OnSelchangeCommentsFont)
	ON_CBN_SELCHANGE(IDC_COMMENTSFONTSIZE, OnSelchangeCommentsFont)
	ON_CBN_SELCHANGE(IDC_TREEFONTLIST, OnSelchangeTreeFont)
	ON_CBN_SELCHANGE(IDC_TREEFONTSIZE, OnSelchangeTreeFont)
	ON_BN_CLICKED(IDC_SPECIFYTREEFONT, OnSpecifytreefont)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPreferencesUIFontsPage message handlers

BOOL CPreferencesUIFontsPage::OnInitDialog()
{
	CPreferencesPageBase::OnInitDialog();

	// disable translation of user-entered text
	CLocalizer::EnableTranslation(m_cbTreeFonts, FALSE);

	return TRUE;
}

void CPreferencesUIFontsPage::InitTooltips()
{
	AddTooltip(IDC_SPECIFYTREEFONT, IDS_PREFTIP_COL_TASKFONT);
	AddTooltip(IDC_TREEFONTLIST, IDS_PREFTIP_COL_TASKFONT);
	AddTooltip(IDC_TREEFONTSIZE, IDS_PREFTIP_COL_TASKFONT);
	AddTooltip(IDC_COMMENTSUSETREEFONT, IDS_PREFTIP_COL_SAMECOMMENTS);
	AddTooltip(IDC_REMINDERSUSETREEFONT, IDS_PREFTIP_COL_SAMEREMINDERS);
	AddTooltip(IDC_FINDTASKSUSETREEFONT, IDS_PREFTIP_COL_SAMEFIND);
	AddTooltip(IDC_SPECIFYCOMMENTSFONT, IDS_PREFTIP_COL_COMMENTSFONT);
	AddTooltip(IDC_COMMENTSFONTLIST, IDS_PREFTIP_COL_COMMENTSFONT);
	AddTooltip(IDC_COMMENTSFONTSIZE, IDS_PREFTIP_COL_COMMENTSFONT);
}

void CPreferencesUIFontsPage::AddSearchText(CStringArray& aText) const
{
	CFontNameComboBox::GetFontNames(aText);

	aText.Add(m_sTreeFont);
	aText.Add(m_sCommentsFont);
}

void CPreferencesUIFontsPage::OnFirstShow()
{
	CPreferencesPageBase::OnFirstShow();

	GetDlgItem(IDC_TREEFONTSIZE)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_TREEFONTSIZELABEL)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_TREEFONTLIST)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_COMMENTSUSETREEFONT)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_REMINDERSUSETREEFONT)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_FINDTASKSUSETREEFONT)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_SPECIFYCOMMENTSFONT)->EnableWindow(!m_bCommentsUseTreeFont || !m_bSpecifyTreeFont);

	BOOL bEnableCommentsFont = m_bSpecifyCommentsFont && (!m_bSpecifyTreeFont || !m_bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTSIZE)->EnableWindow(bEnableCommentsFont);
	GetDlgItem(IDC_COMMENTSFONTSIZELABEL)->EnableWindow(bEnableCommentsFont);
	GetDlgItem(IDC_COMMENTSFONTLIST)->EnableWindow(bEnableCommentsFont);

	UpdateData(FALSE);
}

void CPreferencesUIFontsPage::OnSpecifytreefont()
{
	UpdateData();

	GetDlgItem(IDC_TREEFONTLIST)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_TREEFONTSIZE)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_TREEFONTSIZELABEL)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_COMMENTSUSETREEFONT)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_REMINDERSUSETREEFONT)->EnableWindow(m_bSpecifyTreeFont);
	GetDlgItem(IDC_FINDTASKSUSETREEFONT)->EnableWindow(m_bSpecifyTreeFont);

	BOOL bCommentsUseTreeFont = (m_bSpecifyTreeFont && m_bCommentsUseTreeFont);

	GetDlgItem(IDC_SPECIFYCOMMENTSFONT)->EnableWindow(!bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTSIZE)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTSIZELABEL)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTLIST)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);

	CPreferencesPageBase::OnControlChange();
}

BOOL CPreferencesUIFontsPage::GetTreeFont(CString& sFaceName, int& nPointSize) const
{
	if (m_bSpecifyTreeFont)
	{
		sFaceName = m_sTreeFont;
		nPointSize = m_nTreeFontSize;
	}

	return m_bSpecifyTreeFont;
}

BOOL CPreferencesUIFontsPage::GetTreeFont(CString& sFaceName, int& nPointSize, HFONT hFontFallback) const
{
	if (!hFontFallback)
	{
		ASSERT(0);
		return FALSE;
	}

	if (!GetTreeFont(sFaceName, nPointSize))
		nPointSize = GraphicsMisc::GetFontNameAndPointSize(hFontFallback, sFaceName);

	return TRUE;
}

BOOL CPreferencesUIFontsPage::IncrementTreeFontSize(BOOL bLarger, HFONT hFontFallback)
{
	CString sFaceName;
	int nPointSize;

	VERIFY(GetTreeFont(sFaceName, nPointSize, hFontFallback));

	int nNewSize = GetNextTreeFontIncrement(nPointSize, bLarger);

	if (nNewSize == nPointSize)
		return FALSE;

	// else
	m_nTreeFontSize = nNewSize;
	m_sTreeFont = sFaceName;
	m_bSpecifyTreeFont = TRUE;

	return TRUE;
}

int CPreferencesUIFontsPage::GetNextTreeFontIncrement(int nPointSize, BOOL bLarger) const
{
	static int FONTSIZES[] = { 8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24 };
	static int NUM_FONTSIZES = (sizeof(FONTSIZES) / sizeof(int));

	int nFind = NUM_FONTSIZES;

	while (nFind--)
	{
		if (FONTSIZES[nFind] == nPointSize)
			break;
	}

	if (nFind == -1)
	{
		if (nPointSize < FONTSIZES[0])
			nFind = 0;
		else
			nFind = (NUM_FONTSIZES - 1);
	}

	nFind += (bLarger ? 1 : -1);
	nFind = max(0, min(nFind, (NUM_FONTSIZES - 1)));

	return FONTSIZES[nFind];
}

BOOL CPreferencesUIFontsPage::CanIncrementTreeFontSize(BOOL bLarger, HFONT hFontFallback) const
{
	CString sFaceName;
	int nPointSize;

	VERIFY(GetTreeFont(sFaceName, nPointSize, hFontFallback));

	return (GetNextTreeFontIncrement(nPointSize, bLarger) != nPointSize);
}

BOOL CPreferencesUIFontsPage::RestoreTreeFontSize(HFONT hFontDefault)
{
	CString sFaceName;
	int nPointSize;

	if (!GetTreeFont(sFaceName, nPointSize))
		return FALSE;

	CString sDefFaceName;
	int nDefPointSize = GraphicsMisc::GetFontNameAndPointSize(hFontDefault, sDefFaceName);

	// If the font name is the same just turn off the tree font altogether
	if (sFaceName == sDefFaceName)
	{
		m_bSpecifyTreeFont = FALSE;
	}
	else
	{
		m_nTreeFontSize = nDefPointSize;
	}

	return TRUE;
}

BOOL CPreferencesUIFontsPage::GetCommentsFont(CString& sFaceName, int& nPointSize) const
{
	if ((m_bSpecifyTreeFont && m_bCommentsUseTreeFont) || !m_bSpecifyCommentsFont)
		return FALSE;

	sFaceName = m_sCommentsFont;
	nPointSize = m_nCommentsFontSize;

	return m_bSpecifyCommentsFont;
}

void CPreferencesUIFontsPage::OnCommentsusetreefont()
{
	UpdateData();

	BOOL bCommentsUseTreeFont = (m_bCommentsUseTreeFont && m_bSpecifyTreeFont);

	GetDlgItem(IDC_SPECIFYCOMMENTSFONT)->EnableWindow(!bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTSIZE)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTSIZELABEL)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTLIST)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);

	CPreferencesPageBase::OnControlChange(IDC_COMMENTSFONTLIST);
}

void CPreferencesUIFontsPage::OnSpecifycommentsfont()
{
	UpdateData();

	BOOL bCommentsUseTreeFont = (m_bCommentsUseTreeFont && m_bSpecifyTreeFont);
	GetDlgItem(IDC_COMMENTSFONTSIZE)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTSIZELABEL)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);
	GetDlgItem(IDC_COMMENTSFONTLIST)->EnableWindow(m_bSpecifyCommentsFont && !bCommentsUseTreeFont);

	CPreferencesPageBase::OnControlChange(IDC_COMMENTSFONTLIST);
}

void CPreferencesUIFontsPage::OnSelchangeCommentsFont()
{
	UpdateData();

	CPreferencesPageBase::OnControlChange(IDC_COMMENTSFONTLIST);
}

void CPreferencesUIFontsPage::OnSelchangeTreeFont()
{
	UpdateData();

	if (m_bCommentsUseTreeFont)
		CPreferencesPageBase::OnControlChange(IDC_COMMENTSFONTLIST);
}

void CPreferencesUIFontsPage::LoadPreferences(const IPreferences* pPrefs, LPCTSTR szKey)
{
	m_sTreeFont = pPrefs->GetProfileString(szKey, _T("TreeFont"), _T("Arial"));
	m_nTreeFontSize = pPrefs->GetProfileInt(szKey, _T("FontSize"), DEFFONTSIZE);
	m_bSpecifyTreeFont = pPrefs->GetProfileInt(szKey, _T("SpecifyTreeFont"), FALSE);
	m_sCommentsFont = pPrefs->GetProfileString(szKey, _T("CommentsFont"), _T("Arial"));
	m_nCommentsFontSize = pPrefs->GetProfileInt(szKey, _T("CommentsFontSize"), DEFFONTSIZE);
	m_bSpecifyCommentsFont = pPrefs->GetProfileInt(szKey, _T("SpecifyCommentsFont"), TRUE);
	m_bCommentsUseTreeFont = pPrefs->GetProfileInt(szKey, _T("CommentsUseTreeFont"), FALSE);
	m_bRemindersUseTreeFont = pPrefs->GetProfileInt(szKey, _T("RemindersUseTreeFont"), FALSE);
	m_bFindTasksUseTreeFont = pPrefs->GetProfileInt(szKey, _T("FindTasksUseTreeFont"), FALSE);
}

void CPreferencesUIFontsPage::SavePreferences(IPreferences* pPrefs, LPCTSTR szKey) const
{
	pPrefs->WriteProfileString(szKey, _T("TreeFont"), m_sTreeFont);
	pPrefs->WriteProfileInt(szKey, _T("FontSize"), m_nTreeFontSize);
	pPrefs->WriteProfileInt(szKey, _T("SpecifyTreeFont"), m_bSpecifyTreeFont);
	pPrefs->WriteProfileString(szKey, _T("CommentsFont"), m_sCommentsFont);
	pPrefs->WriteProfileInt(szKey, _T("CommentsFontSize"), m_nCommentsFontSize);
	pPrefs->WriteProfileInt(szKey, _T("SpecifyCommentsFont"), m_bSpecifyCommentsFont);
	pPrefs->WriteProfileInt(szKey, _T("CommentsUseTreeFont"), m_bCommentsUseTreeFont);
	pPrefs->WriteProfileInt(szKey, _T("RemindersUseTreeFont"), m_bRemindersUseTreeFont);
	pPrefs->WriteProfileInt(szKey, _T("FindTasksUseTreeFont"), m_bFindTasksUseTreeFont);
}
