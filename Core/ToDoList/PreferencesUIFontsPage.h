// PreferencesUIFontsPage.h : header file
//

#if !defined(AFX_PREFERENCESUIFONTSPAGE_H__9612D6FB_2A00_46DA_99A4_1AC6270F0610__INCLUDED_)
#define AFX_PREFERENCESUIFONTSPAGE_H__9612D6FB_2A00_46DA_99A4_1AC6270F0610__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////

#include "..\shared\preferencesbase.h"

#include "..\3rdparty\fontcombobox.h"

#include <afxtempl.h>

/////////////////////////////////////////////////////////////////////////////
// CPreferencesUIFontsPage dialog

class CPreferencesUIFontsPage : public CPreferencesPageBase
{
// Construction
public:
	CPreferencesUIFontsPage();
	~CPreferencesUIFontsPage();

	BOOL GetTreeFont(CString& sFaceName, int& nPointSize) const;
	BOOL IncrementTreeFontSize(BOOL bLarger, HFONT hFontFallback);
	BOOL CanIncrementTreeFontSize(BOOL bLarger, HFONT hFontFallback) const;
	BOOL RestoreTreeFontSize(HFONT hFontDefault);
	BOOL GetCommentsFont(CString& sFaceName, int& nPointSize) const;
	BOOL GetCommentsUseTreeFont() const { return m_bSpecifyTreeFont && m_bCommentsUseTreeFont; }
	BOOL GetRemindersUseTreeFont() const { return m_bSpecifyTreeFont && m_bRemindersUseTreeFont; }
	BOOL GetFindTasksUseTreeFont() const { return m_bSpecifyTreeFont && m_bFindTasksUseTreeFont; }

protected:
	CComboBox m_cbTreeFontSize, m_cbCommentsFontSize;
	CFontNameComboBox m_cbTreeFonts, m_cbCommentsFonts;

	BOOL m_bCommentsUseTreeFont;
	BOOL m_bRemindersUseTreeFont;
	BOOL m_bFindTasksUseTreeFont;
	BOOL m_bSpecifyTreeFont;
	BOOL m_bSpecifyCommentsFont;

	int m_nTreeFontSize;
	int m_nCommentsFontSize;

	CString m_sTreeFont;
	CString m_sCommentsFont;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnFirstShow();
	virtual void InitTooltips();
	virtual void AddSearchText(CStringArray& aText) const;

	afx_msg void OnCommentsusetreefont();
	afx_msg void OnSpecifycommentsfont();
	afx_msg void OnSelchangeCommentsFont();
	afx_msg void OnSelchangeTreeFont();
	afx_msg void OnSpecifytreefont();
	DECLARE_MESSAGE_MAP()

protected:
	int GetNextTreeFontIncrement(int nPointSize, BOOL bLarger) const;
	BOOL GetTreeFont(CString& sFaceName, int& nPointSize, HFONT hFontFallback) const;

	virtual void LoadPreferences(const IPreferences* pPrefs, LPCTSTR szKey);
	virtual void SavePreferences(IPreferences* pPrefs, LPCTSTR szKey) const;
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PREFERENCESUIFONTSPAGE_H__9612D6FB_2A00_46DA_99A4_1AC6270F0610__INCLUDED_)
