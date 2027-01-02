// PreferencesTest.cpp: implementation of the CPreferencesTest class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "TDLTest.h"
#include "PreferencesTest.h"

#include "..\shared\misc.h"
#include "..\shared\filemisc.h"

#include "..\ToDoList\PreferencesSearchIndex.h"
#include "..\ToDoList\PreferencesUIPage.h"
#include "..\ToDoList\PreferencesUIFontsPage.h"
#include "..\ToDoList\PreferencesUITasklistColorsPage.h"

#include "..\interfaces\preferences.h"
#include "..\interfaces\uithemefile.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

class CTestPreferencesUIPage : public CPreferencesUIPage
{
public:
	CTestPreferencesUIPage() : CPreferencesUIPage(NULL) {}

	void LoadPreferencesForTest(const IPreferences* pPrefs, LPCTSTR szKey)
	{
		LoadPreferences(pPrefs, szKey);
	}
};

class CTestPreferencesUIFontsPage : public CPreferencesUIFontsPage
{
public:
	void LoadPreferencesForTest(const IPreferences* pPrefs, LPCTSTR szKey)
	{
		LoadPreferences(pPrefs, szKey);
	}
};

class CTestPreferencesUITasklistColorsPage : public CPreferencesUITasklistColorsPage
{
public:
	void LoadPreferencesForTest(const IPreferences* pPrefs, LPCTSTR szKey)
	{
		LoadPreferences(pPrefs, szKey);
	}
};

CPreferencesTest::CPreferencesTest(const CTestUtils& utils) 
	: 
	CTDLTestBase(_T("CPreferencesTest"), utils)
{

}

CPreferencesTest::~CPreferencesTest()
{

}

TESTRESULT CPreferencesTest::Run()
{
	ClearTotals();

	TestQuotedStrings();
	TestCommentBulletPrefixes();
	TestCommentTabSize();
	TestFontPreferences();
	TestTasklistAndCommentsColors();
	TestUIThemeFile();
	TestSearchIndexDialogTemplates();
	TestSearchIndexMatching();
	TestArrayPerformance();
	TestSectionPerformance();

	return GetTotals();
}

void CPreferencesTest::TestQuotedStrings()
{
	CTDCScopedTest test(*this, _T("CPreferencesTest::QuotedStrings"));

	CString sIniPath = FileMisc::GetTempFilePath(_T("TestQuotedStrings"), _T(".ini"));
	FileMisc::DeleteFile(sIniPath);

	CStringArray aValues;
	aValues.Add(_T("\"Jardy Glaube\""));
	aValues.Add(_T("say \"hello\" now"));
	aValues.Add(_T("\""));
	aValues.Add(_T("no quotes"));

	// Write and save
	{
		CPreferences::Initialise(sIniPath, TRUE);

		// scoped so that preferences goes out of scope before release
		{
			CPreferences prefs;

			for (int nItem = 0; nItem < aValues.GetSize(); nItem++)
			{
				CString sKey = Misc::MakeKey(_T("Item%d"), nItem);
				prefs.WriteProfileString(_T("QuotedStrings"), sKey, aValues[nItem]);
			}

			prefs.WriteProfileArray(_T("QuotedArray"), aValues);
			prefs.Save();
		}

		CPreferences::Release();
	}

	// Read back
	{
		CPreferences::Initialise(sIniPath, TRUE);

		{
			CPreferences prefs;

			for (int nItem = 0; nItem < aValues.GetSize(); nItem++)
			{
				CString sKey = Misc::MakeKey(_T("Item%d"), nItem);
				CString sValue = prefs.GetProfileString(_T("QuotedStrings"), sKey);

				ExpectEQ(sValue, aValues[nItem]);
			}

			CStringArray aReloaded;
			prefs.GetProfileArray(_T("QuotedArray"), aReloaded, TRUE);

			ExpectEQ(aReloaded, aValues, TRUE);
		}

		CPreferences::Release();
	}

	FileMisc::DeleteFile(sIniPath);
}

void CPreferencesTest::TestCommentBulletPrefixes()
{
	CTDCScopedTest test(*this, _T("CPreferencesTest::CommentBulletPrefixes"));

	CString sIniPath = FileMisc::GetTempFilePath(_T("TestCommentBulletPrefixes"), _T(".ini"));
	FileMisc::DeleteFile(sIniPath);

	CPreferences::Initialise(sIniPath, TRUE);

	{
		CPreferences prefs;
		CTestPreferencesUIPage page;

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));
		ExpectEQ(page.GetCommentBulletPrefixes(), _T("- \r\n-> \r\n=> "));

		// An empty saved list must still use the defaults
		CStringArray aEmpty;
		prefs.WriteProfileArray(_T("Preferences\\CommentBulletPrefixes"), aEmpty);

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));
		ExpectEQ(page.GetCommentBulletPrefixes(), _T("- \r\n-> \r\n=> "));
	}

	CPreferences::Release();
	FileMisc::DeleteFile(sIniPath);
}

void CPreferencesTest::TestCommentTabSize()
{
	CTDCScopedTest test(*this, _T("CPreferencesTest::CommentTabSize"));

	CString sIniPath = FileMisc::GetTempFilePath(_T("TestCommentTabSize"), _T(".ini"));
	FileMisc::DeleteFile(sIniPath);

	CPreferences::Initialise(sIniPath, TRUE);

	{
		CPreferences prefs;
		CTestPreferencesUIPage page;

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));
		ExpectEQ(page.GetCommentTabSize(), 2);

		prefs.WriteProfileInt(_T("Preferences"), _T("CommentsTabSize"), 4);
		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));
		ExpectEQ(page.GetCommentTabSize(), 4);

		prefs.WriteProfileInt(_T("Preferences"), _T("CommentsTabSize"), 0);
		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));
		ExpectEQ(page.GetCommentTabSize(), 1);

		prefs.WriteProfileInt(_T("Preferences"), _T("CommentsTabSize"), 99);
		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));
		ExpectEQ(page.GetCommentTabSize(), 16);
	}

	CPreferences::Release();
	FileMisc::DeleteFile(sIniPath);
}

void CPreferencesTest::TestFontPreferences()
{
	CTDCScopedTest test(*this, _T("CPreferencesTest::FontPreferences"));

	CString sIniPath = FileMisc::GetTempFilePath(_T("TestFontPreferences"), _T(".ini"));
	FileMisc::DeleteFile(sIniPath);

	CPreferences::Initialise(sIniPath, TRUE);

	{
		CPreferences prefs;
		CTestPreferencesUIFontsPage page;

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));

		CString sFaceName;
		int nPointSize = 0;
		ExpectFalse(page.GetTreeFont(sFaceName, nPointSize));
		ExpectTrue(page.GetCommentsFont(sFaceName, nPointSize));
		ExpectEQ(sFaceName, _T("Arial"));
		ExpectEQ(nPointSize, 8);
		ExpectTrue(page.GetCommentsUseTreeFont() == FALSE);
		ExpectTrue(page.GetRemindersUseTreeFont() == FALSE);
		ExpectTrue(page.GetFindTasksUseTreeFont() == FALSE);

		prefs.WriteProfileString(_T("Preferences"), _T("TreeFont"), _T("Tahoma"));
		prefs.WriteProfileInt(_T("Preferences"), _T("FontSize"), 12);
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyTreeFont"), TRUE);
		prefs.WriteProfileInt(_T("Preferences"), _T("CommentsUseTreeFont"), TRUE);
		prefs.WriteProfileString(_T("Preferences"), _T("CommentsFont"), _T("Courier New"));
		prefs.WriteProfileInt(_T("Preferences"), _T("CommentsFontSize"), 10);
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyCommentsFont"), TRUE);

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));

		ExpectTrue(page.GetTreeFont(sFaceName, nPointSize));
		ExpectEQ(sFaceName, _T("Tahoma"));
		ExpectEQ(nPointSize, 12);
		ExpectTrue(page.GetCommentsUseTreeFont());
		ExpectFalse(page.GetCommentsFont(sFaceName, nPointSize));
	}

	CPreferences::Release();
	FileMisc::DeleteFile(sIniPath);
}

void CPreferencesTest::TestTasklistAndCommentsColors()
{
	CTDCScopedTest test(*this, _T("CPreferencesTest::TasklistAndCommentsColors"));

	CString sIniPath = FileMisc::GetTempFilePath(_T("TestTasklistAndCommentsColors"), _T(".ini"));
	FileMisc::DeleteFile(sIniPath);

	CPreferences::Initialise(sIniPath, TRUE);

	{
		CPreferences prefs;
		CTestPreferencesUITasklistColorsPage page;

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));

		ExpectEQ(page.GetTasklistBackgroundColor(), CLR_NONE);
		ExpectEQ(page.GetTasklistTextColor(), CLR_NONE);
		ExpectEQ(page.GetTasklistCommentsColor(), CLR_NONE);
		ExpectEQ(page.GetCommentsBackgroundColor(), CLR_NONE);
		ExpectEQ(page.GetCommentsTextColor(), CLR_NONE);

		const COLORREF crBack = RGB(10, 20, 30);
		const COLORREF crText = RGB(200, 210, 220);
		const COLORREF crComments = RGB(120, 130, 140);

		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyTasklistBackgroundColor"), TRUE);
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyTasklistTextColor"), TRUE);
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyTasklistCommentsColor"), TRUE);
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyCommentsBackgroundColor"), TRUE);
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyCommentsTextColor"), TRUE);

		prefs.WriteProfileInt(_T("Preferences\\Colors"), _T("TasklistBackground"), crBack);
		prefs.WriteProfileInt(_T("Preferences\\Colors"), _T("TasklistText"), crText);
		prefs.WriteProfileInt(_T("Preferences\\Colors"), _T("TasklistComments"), crComments);
		prefs.WriteProfileInt(_T("Preferences\\Colors"), _T("CommentsBackground"), crBack);
		prefs.WriteProfileInt(_T("Preferences\\Colors"), _T("CommentsText"), crText);

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));

		ExpectEQ(page.GetTasklistBackgroundColor(), crBack);
		ExpectEQ(page.GetTasklistTextColor(), crText);
		ExpectEQ(page.GetTasklistCommentsColor(), crComments);
		ExpectEQ(page.GetCommentsBackgroundColor(), crBack);
		ExpectEQ(page.GetCommentsTextColor(), crText);

		// Unchecked entries ignore any stored colours
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyTasklistBackgroundColor"), FALSE);
		prefs.WriteProfileInt(_T("Preferences"), _T("SpecifyCommentsTextColor"), FALSE);

		page.LoadPreferencesForTest((const IPreferences*)prefs, _T("Preferences"));

		ExpectEQ(page.GetTasklistBackgroundColor(), CLR_NONE);
		ExpectEQ(page.GetTasklistTextColor(), crText);
		ExpectEQ(page.GetCommentsBackgroundColor(), crBack);
		ExpectEQ(page.GetCommentsTextColor(), CLR_NONE);
	}

	CPreferences::Release();
	FileMisc::DeleteFile(sIniPath);
}

void CPreferencesTest::TestUIThemeFile()
{
	CTDCScopedTest test(*this, _T("CPreferencesTest::UIThemeFile"));

	CString sIniPath = FileMisc::GetTempFilePath(_T("TestUIThemeFile"), _T(".xml"));
	FileMisc::DeleteFile(sIniPath);

	CUIThemeFile theme;

	// Missing text colours derive from the background
	{
		CString sXml =
			_T("<TODOLIST><UITHEME STYLE=\"GRADIENT\">")
			_T("<COLOR NAME=\"APPBACKDARK\" R=\"60\" G=\"60\" B=\"60\"/>")
			_T("<COLOR NAME=\"APPBACKLIGHT\" R=\"60\" G=\"60\" B=\"60\"/>")
			_T("<COLOR NAME=\"STATUSBARLIGHT\" R=\"60\" G=\"60\" B=\"60\"/>")
			_T("</UITHEME></TODOLIST>");

		FileMisc::SaveFile(sIniPath, sXml, SFEF_UTF8);
		ExpectTrue(theme.LoadThemeFile(sIniPath));
		ExpectEQ(theme.crAppText, RGB(255, 255, 255));
		ExpectEQ(theme.crStatusBarText, RGB(255, 255, 255));
	}
	{
		CString sXml =
			_T("<TODOLIST><UITHEME STYLE=\"GRADIENT\">")
			_T("<COLOR NAME=\"APPBACKDARK\" R=\"220\" G=\"230\" B=\"240\"/>")
			_T("<COLOR NAME=\"APPBACKLIGHT\" R=\"220\" G=\"230\" B=\"240\"/>")
			_T("<COLOR NAME=\"STATUSBARLIGHT\" R=\"220\" G=\"230\" B=\"240\"/>")
			_T("</UITHEME></TODOLIST>");

		FileMisc::SaveFile(sIniPath, sXml, SFEF_UTF8);
		ExpectTrue(theme.LoadThemeFile(sIniPath));
		ExpectEQ(theme.crAppText, RGB(0, 0, 0));
		ExpectEQ(theme.crStatusBarText, RGB(0, 0, 0));
	}

	// Explicit text colours are retained
	{
		CString sXml =
			_T("<TODOLIST><UITHEME STYLE=\"GRADIENT\">")
			_T("<COLOR NAME=\"APPBACKDARK\" R=\"60\" G=\"60\" B=\"60\"/>")
			_T("<COLOR NAME=\"APPBACKLIGHT\" R=\"60\" G=\"60\" B=\"60\"/>")
			_T("<COLOR NAME=\"APPTEXT\" R=\"1\" G=\"2\" B=\"3\"/>")
			_T("<COLOR NAME=\"STATUSBARTEXT\" R=\"4\" G=\"5\" B=\"6\"/>")
			_T("</UITHEME></TODOLIST>");

		FileMisc::SaveFile(sIniPath, sXml, SFEF_UTF8);
		ExpectTrue(theme.LoadThemeFile(sIniPath));
		ExpectEQ(theme.crAppText, RGB(1, 2, 3));
		ExpectEQ(theme.crStatusBarText, RGB(4, 5, 6));
	}

	FileMisc::DeleteFile(sIniPath);
}

void CPreferencesTest::TestSectionPerformance()
{
	if (!m_utils.GetWantPerformanceTests())
	{
		_tprintf(_T("Add '-p' to run CPreferencesTest::SectionPerformance\n"));
		return;
	}

	CTDCScopedTest test(*this, _T("CPreferencesTest::SectionPerformance"));

	CString sIniPath = FileMisc::GetTempFilePath(_T("Test"), _T(".ini"));

	FileMisc::DeleteFile(sIniPath);
	CPreferences::Initialise(sIniPath, TRUE);

	CPreferences prefs;
	int nNumSection = 1000, nNumEntry = 50;

	// Writing
	{
		DWORD dwTickStart = GetTickCount();

		for (int k = 0; k < 10; k++)
		{
			for (int nEntry = 0; nEntry < nNumEntry; nEntry++)
			{
				CString sEntryKey = Misc::MakeKey(_T("Entry%d"), nEntry);

				for (int nSection = 0; nSection < nNumSection; nSection++)
				{
					CString sSectionKey = Misc::MakeKey(_T("Section%d"), nSection);

					prefs.WriteProfileInt(sSectionKey, sEntryKey, nSection * nEntry);
				}
			}
		}

		DWORD dwDuration = (GetTickCount() - dwTickStart);
		_tprintf(_T("Writing %d sections x %d entries took %ld ms\n"), nNumSection, nNumEntry, dwDuration / 10);
	}

	// Reading
	{
		DWORD dwTickStart = GetTickCount();
		int nSum = 0;

		for (int k = 0; k < 10; k++)
		{
			for (int nEntry = 0; nEntry < nNumEntry; nEntry++)
			{
				CString sEntryKey = Misc::MakeKey(_T("Entry%d"), nEntry);

				for (int nSection = 0; nSection < nNumSection; nSection++)
				{
					CString sSectionKey = Misc::MakeKey(_T("Section%d"), nSection);

					nSum += prefs.GetProfileInt(sSectionKey, sEntryKey, nSection * nEntry);
				}
			}
		}

		DWORD dwDuration = (GetTickCount() - dwTickStart);
		_tprintf(_T("Reading %d sections x %d entries took %ld ms\n"), nNumSection, nNumEntry, dwDuration / 10);
	}

#ifndef _DEBUG
	// Reset preferences to prevent a save affecting timing
	CPreferences::Release();
#endif
}

void CPreferencesTest::TestSearchIndexDialogTemplates()
{
	CTDCScopedTest test(*this, _T("CPreferencesSearchIndex::DialogTemplates"));

	CString sExe = GetToDoListExePath();

	if (!FileMisc::FileExists(sExe))
	{
		_tprintf(_T("    Skipped: '%s' not found\n"), (LPCTSTR)sExe);
		return;
	}

	HMODULE hMod = ::LoadLibraryEx(sExe, NULL, LOAD_LIBRARY_AS_DATAFILE);

	if (!ExpectTrue(hMod != NULL))
		return;

	ExpectTrue(ContainsTemplateText(hMod, 139, _T("&Home Folder")));       // IDD_PREFGEN_PAGE
	ExpectTrue(ContainsTemplateText(hMod, 158, _T("&Preview results")));  // IDD_PREFEXPORT_PAGE
	ExpectTrue(ContainsTemplateText(hMod, 341, _T("&Tasklist font")));    // IDD_PREFUIFONTS_PAGE
	ExpectTrue(ContainsTemplateText(hMod, 157, _T("&Use the following colour theme"))); // IDD_PREFUITASKLISTCOLORS_PAGE
	ExpectTrue(ContainsTemplateText(hMod, 142, _T("&Show menu item IDs"))); // IDD_PREFSHORTCUTS_PAGE (DIALOGEX)

	::FreeLibrary(hMod);
}

void CPreferencesTest::TestSearchIndexMatching()
{
	CTDCScopedTest test(*this, _T("CPreferencesSearchIndex::Matching"));

	CPreferencesSearchIndex index;
	index.SetPageCount(3);

	index.AddText(0, _T("Home Folder"));
	index.AddText(1, _T("Tasklist font"));
	index.AddText(1, _T("Tahoma"));
	index.SetAlwaysMatches(2);

	CStringArray aTerms;
	aTerms.Add(_T("FOLDER"));

	ExpectTrue(index.PageMatches(0, aTerms));
	ExpectFalse(index.PageMatches(1, aTerms));
	ExpectTrue(index.PageMatches(2, aTerms));

	aTerms.RemoveAll();
	aTerms.Add(_T("tahoma"));

	ExpectTrue(index.PageMatches(1, aTerms));

	aTerms.RemoveAll();
	aTerms.Add(_T("nomatch"));

	ExpectFalse(index.PageMatches(0, aTerms));
	ExpectFalse(index.PageMatches(1, aTerms));
}

BOOL CPreferencesTest::ContainsTemplateText(HMODULE hMod, int nID, LPCTSTR szExpected)
{
	HRSRC hRes = ::FindResource(hMod, MAKEINTRESOURCE(nID), RT_DIALOG);

	if (!hRes)
		return FALSE;

	HGLOBAL hMem = ::LoadResource(hMod, hRes);

	if (!hMem)
		return FALSE;

	const DLGTEMPLATE* pTemplate = reinterpret_cast<const DLGTEMPLATE*>(::LockResource(hMem));

	if (!pTemplate)
		return FALSE;

	CStringArray aText;

	if (!CPreferencesSearchIndex::ParseDialogTemplate(pTemplate, aText))
		return FALSE;

	for (int nText = 0; nText < aText.GetSize(); nText++)
	{
		if (aText[nText] == szExpected)
			return TRUE;
	}

	return FALSE;
}

CString CPreferencesTest::GetToDoListExePath()
{
	CString sConfig(FileMisc::GetFileNameFromPath(FileMisc::GetAppFolder()));
	CString sExe = FileMisc::GetAppFolder();

	sExe += _T("\\..\\..\\ToDoList\\");
	sExe += sConfig;
	sExe += _T("\\ToDoList.exe");

	return FileMisc::GetFullPath(sExe);
}

void CPreferencesTest::TestArrayPerformance()
{
	if (!m_utils.GetWantPerformanceTests())
	{
		_tprintf(_T("Add '-p' to run CPreferencesTest::TestArrayPerformance\n"));
		return;
	}

	CTDCScopedTest test(*this, _T("CPreferencesTest::TestArrayPerformance"));

	// Separate items
	{
		CString sIniPath = FileMisc::GetTempFilePath(_T("TestSeparateArrayItems"), _T(".ini"));
		int nTestSize = 100;

		for (int i = 0; i < 3; i++)
		{
			FileMisc::DeleteFile(sIniPath);
			CPreferences::Initialise(sIniPath, TRUE);

			// scoped so that preferences goes out of scope before release
			{
				CPreferences prefs;

				CDWordArray aItems;
				InitArray(aItems, nTestSize);

				// Write test
				{

					DWORD dwTickStart = GetTickCount();

					for (int k = 0; k < 10; k++)
					{
						for (int i = 0; i < nTestSize; i++)
						{
							prefs.WriteProfileString(_T("Preferences\\SeparateItems"), Misc::MakeKey(_T("Item%d"), i), Misc::Format(aItems[i]));
						}
					}

					DWORD dwDuration = (GetTickCount() - dwTickStart);
					_tprintf(_T("Writing %d separate items took %ld ms\n"), nTestSize, dwDuration / 10);
				}

				// Read test
				{
					DWORD dwTickStart = GetTickCount();

					for (int k = 0; k < 10; k++)
					{
						for (int i = 0; i < nTestSize; i++)
						{
							CString sItem = prefs.GetProfileString(_T("Preferences\\SeparateItems"), Misc::MakeKey(_T("Item%d"), i));
						}
					}

					DWORD dwDuration = (GetTickCount() - dwTickStart);
					_tprintf(_T("Reading %d separate items took %ld ms\n"), nTestSize, dwDuration / 10);
				}

				// Saving
				{
					DWORD dwTickStart = GetTickCount();

					for (int k = 0; k < 10; k++)
					{
						// Have to change something to cause it to save again
						prefs.WriteProfileInt(_T("Preferences"), _T("Test"), k);

						prefs.Save();
					}

					DWORD dwDuration = (GetTickCount() - dwTickStart);
					_tprintf(_T("Saving %d separate items took %ld ms\n"), nTestSize, dwDuration / 10);
				}
			}

			CPreferences::Release();

			nTestSize *= 10;
		}

	}

	// Single concatenated item
	{
		CString sIniPath = FileMisc::GetTempFilePath(_T("TestSingleArrayItem"), _T(".ini"));
		int nTestSize = 100;

		for (int i = 0; i < 3; i++)
		{
			FileMisc::DeleteFile(sIniPath);
			CPreferences::Initialise(sIniPath, TRUE);

			// scoped so that preferences goes out of scope before release
			{
				CPreferences prefs;

				CDWordArray aItems;
				InitArray(aItems, nTestSize);

				// Write test
				{
					DWORD dwTickStart = GetTickCount();

					for (int k = 0; k < 10; k++)
						prefs.WriteProfileString(_T("Preferences"), _T("SingleItem"), Misc::FormatArray(aItems, ','));

					DWORD dwDuration = (GetTickCount() - dwTickStart);
					_tprintf(_T("Writing single %d item took %ld ms\n"), nTestSize, dwDuration / 10);
				}

				// Read test
				{
					DWORD dwTickStart = GetTickCount();

					for (int k = 0; k < 10; k++)
					{
						CString sItem = prefs.GetProfileString(_T("Preferences"), _T("SingleItem"));
						Misc::Split(sItem, aItems, ',');
					}

					DWORD dwDuration = (GetTickCount() - dwTickStart);
					_tprintf(_T("Reading single %d item took %ld ms\n"), nTestSize, dwDuration / 10);
				}

				// Saving
				{
					DWORD dwTickStart = GetTickCount();

					for (int k = 0; k < 10; k++)
					{
						// Have to change something to cause it to save again
						prefs.WriteProfileInt(_T("Preferences"), _T("Test"), k);

						prefs.Save();
					}

					DWORD dwDuration = (GetTickCount() - dwTickStart);
					_tprintf(_T("Saving single %d item took %ld ms\n"), nTestSize, dwDuration / 10);
				}

			}

			CPreferences::Release();

			nTestSize *= 10;
		}
	}
}

void CPreferencesTest::InitArray(CDWordArray& aItems, int nSize)
{
	aItems.RemoveAll();

	for (int i = 0; i < nSize; i++)
		aItems.Add(i);
}
