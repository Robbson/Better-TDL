#if !defined(AFX_TDLMARKDOWNSTYLECOMBOBOX_H__2B7E5B0C_6F0D_4D62_9A9B_5B5A0C3C7F41__INCLUDED_)
#define AFX_TDLMARKDOWNSTYLECOMBOBOX_H__2B7E5B0C_6F0D_4D62_9A9B_5B5A0C3C7F41__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CTDLMarkdownStyleComboBox window

class CTDLMarkdownStyleComboBox : public CComboBox
{
public:
	CTDLMarkdownStyleComboBox();
	virtual ~CTDLMarkdownStyleComboBox();

	void RefreshStyles();
	BOOL EnsureStylesLoaded();
	CString GetStyleFile() const;
	BOOL SetStyleFile(LPCTSTR szStyleFile);

	void DDX(CDataExchange* pDX, CString& value);

protected:
	CStringArray m_aStyleFiles;
	BOOL m_bStylesLoaded;

protected:
	void BuildCombo();
	int FindStyleFile(LPCTSTR szStyleFile) const;
	void InitItemHeight();
	int CalcMinItemHeight(BOOL bList) const;

protected:
	virtual void PreSubclassWindow();

	afx_msg LRESULT OnSetFont(WPARAM wp, LPARAM lp);

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

#endif // !defined(AFX_TDLMARKDOWNSTYLECOMBOBOX_H__2B7E5B0C_6F0D_4D62_9A9B_5B5A0C3C7F41__INCLUDED_)
