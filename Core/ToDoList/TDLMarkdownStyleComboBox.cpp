// TDLMarkdownStyleComboBox.cpp : implementation file
//

#include "stdafx.h"
#include "TDLMarkdownStyleComboBox.h"
#include "TDLMarkdownPreviewCtrl.h"

#include "..\Shared\HoldRedraw.h"
#include "..\Shared\DlgUnits.h"
#include "..\Shared\GraphicsMisc.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CTDLMarkdownStyleComboBox

CTDLMarkdownStyleComboBox::CTDLMarkdownStyleComboBox()
	:
	m_bStylesLoaded(FALSE)
{
}

CTDLMarkdownStyleComboBox::~CTDLMarkdownStyleComboBox()
{
}

BEGIN_MESSAGE_MAP(CTDLMarkdownStyleComboBox, CComboBox)
	ON_MESSAGE(WM_SETFONT, OnSetFont)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTDLMarkdownStyleComboBox message handlers

void CTDLMarkdownStyleComboBox::PreSubclassWindow()
{
	m_bStylesLoaded = FALSE;

	CComboBox::PreSubclassWindow();

	InitItemHeight();
}

LRESULT CTDLMarkdownStyleComboBox::OnSetFont(WPARAM /*wp*/, LPARAM /*lp*/)
{
	Default();
	InitItemHeight();

	return 0;
}

void CTDLMarkdownStyleComboBox::InitItemHeight()
{
	if (!GetSafeHwnd())
		return;

	SetItemHeight(-1, CalcMinItemHeight(FALSE));
	SetItemHeight(0, CalcMinItemHeight(TRUE));
}

int CTDLMarkdownStyleComboBox::CalcMinItemHeight(BOOL bList) const
{
	int nMinHeight = GraphicsMisc::GetFontPixelSize(*this);

	if (bList)
	{
		int nMinDLUHeight = CDlgUnits(GetParent(), TRUE).ToPixelsY(9);
		nMinHeight = max((nMinHeight + 4), nMinDLUHeight);
	}
	else
	{
		int nFudge = 0;

		if (GraphicsMisc::WantDPIScaling())
			nFudge = GraphicsMisc::ScaleByDPIFactor(2);

		nMinHeight += (nFudge + (2*GetSystemMetrics(SM_CYEDGE)));
	}

	return nMinHeight;
}

void CTDLMarkdownStyleComboBox::RefreshStyles()
{
	if (!GetSafeHwnd())
		return;

	m_bStylesLoaded = FALSE;
	BuildCombo();
}

BOOL CTDLMarkdownStyleComboBox::EnsureStylesLoaded()
{
	if (!GetSafeHwnd())
		return FALSE;

	if (!m_bStylesLoaded)
		BuildCombo();

	return (GetCount() > 0);
}

void CTDLMarkdownStyleComboBox::BuildCombo()
{
	ASSERT(GetSafeHwnd());

	CHoldRedraw hr(*this);

	ResetContent();
	m_aStyleFiles.RemoveAll();

	CStringArray aStyleFiles;
	CTDLMarkdownPreviewCtrl::GetStyleFiles(aStyleFiles);

	for (int nStyle = 0; nStyle < aStyleFiles.GetSize(); nStyle++)
	{
		if (AddString(CTDLMarkdownPreviewCtrl::GetStyleDisplayName(aStyleFiles[nStyle])) != CB_ERR)
			m_aStyleFiles.Add(aStyleFiles[nStyle]);
	}

	m_bStylesLoaded = TRUE;
}

int CTDLMarkdownStyleComboBox::FindStyleFile(LPCTSTR szStyleFile) const
{
	CString sStyleFile(CTDLMarkdownPreviewCtrl::GetStyleFileKey(szStyleFile));

	if (sStyleFile.IsEmpty())
		return CB_ERR;

	for (int nStyle = 0; nStyle < m_aStyleFiles.GetSize(); nStyle++)
	{
		if (m_aStyleFiles[nStyle].CompareNoCase(sStyleFile) == 0)
			return nStyle;
	}

	return CB_ERR;
}

CString CTDLMarkdownStyleComboBox::GetStyleFile() const
{
	if (GetSafeHwnd())
	{
		const int nSel = GetCurSel();

		if ((nSel >= 0) && (nSel < m_aStyleFiles.GetSize()))
			return m_aStyleFiles[nSel];
	}

	return CTDLMarkdownPreviewCtrl::GetDefaultStyleFile();
}

BOOL CTDLMarkdownStyleComboBox::SetStyleFile(LPCTSTR szStyleFile)
{
	if (!GetSafeHwnd())
		return FALSE;

	EnsureStylesLoaded();

	int nSel = FindStyleFile(szStyleFile);

	if (nSel == CB_ERR)
		nSel = FindStyleFile(CTDLMarkdownPreviewCtrl::GetDefaultStyleFile());

	if (nSel == CB_ERR)
	{
		SetCurSel(-1);
		return FALSE;
	}

	SetCurSel(nSel);
	return TRUE;
}

void CTDLMarkdownStyleComboBox::DDX(CDataExchange* pDX, CString& value)
{
	if (pDX->m_bSaveAndValidate)
		value = GetStyleFile();
	else
		SetStyleFile(value);
}
