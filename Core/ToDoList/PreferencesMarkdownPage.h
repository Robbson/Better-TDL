#if !defined(AFX_PREFERENCESMARKDOWNPAGE_H__6B2B5D6C_3D4E_4F0A_9C7D_2D1A45D0E5A1__INCLUDED_)
#define AFX_PREFERENCESMARKDOWNPAGE_H__6B2B5D6C_3D4E_4F0A_9C7D_2D1A45D0E5A1__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\shared\preferencesbase.h"
#include "TDLMarkdownStyleComboBox.h"

/////////////////////////////////////////////////////////////////////////////

class CPreferencesMarkdownPage : public CPreferencesPageBase
{
public:
	CPreferencesMarkdownPage();
	virtual ~CPreferencesMarkdownPage();

	virtual void LoadPreferences(const IPreferences* pPrefs, LPCTSTR szKey);
	virtual void SavePreferences(IPreferences* pPrefs, LPCTSTR szKey) const;
	virtual void AddSearchText(CStringArray& aText) const;

protected:
	CString m_sStyleFile;
	BOOL m_bDarkModeOverride;
	CTDLMarkdownStyleComboBox m_cbStyle;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual void OnFirstShow();

	DECLARE_MESSAGE_MAP()
};

#endif // !defined(AFX_PREFERENCESMARKDOWNPAGE_H__6B2B5D6C_3D4E_4F0A_9C7D_2D1A45D0E5A1__INCLUDED_)
