#include "stdafx.h"
#include <vcclr.h>

#using "TDLMarkdown.dll"

using namespace System;
using namespace TDLMarkdown;

extern "C"
{
	// Returns the required buffer size in characters including the null terminator.
	// If szHtml is null/empty or too small the required size is returned (or its
	// negation when the supplied buffer is too small). Returns 0 on failure.
	__declspec(dllexport) int TDLMarkdownToHtmlEx(const wchar_t* szMarkdown,
													const wchar_t* szBulletPrefixes,
													int bAllowRawHtml,
													int nTabWidth,
													wchar_t* szHtml,
													int cchHtml)
	{
		try
		{
			String^ markdown = (szMarkdown == nullptr) ? String::Empty : gcnew String(szMarkdown);
			String^ prefixes = (szBulletPrefixes == nullptr) ? String::Empty : gcnew String(szBulletPrefixes);
			String^ html = MarkdownConverter::ToHtml(markdown, prefixes, bAllowRawHtml != 0, nTabWidth);

			int nLen = html->Length;
			int nRequired = (nLen + 1);

			if ((szHtml == nullptr) || (cchHtml <= 0))
				return nRequired;

			if (cchHtml < nRequired)
				return -nRequired;

			pin_ptr<const wchar_t> pinHtml = PtrToStringChars(html);
			memcpy(szHtml, pinHtml, (nLen * sizeof(wchar_t)));
			szHtml[nLen] = L'\0';

			return nRequired;
		}
		catch (...)
		{
			return 0;
		}
	}

	__declspec(dllexport) int TDLMarkdownToHtml(const wchar_t* szMarkdown,
												  const wchar_t* szBulletPrefixes,
												  int bAllowRawHtml,
												  wchar_t* szHtml,
												  int cchHtml)
	{
		return TDLMarkdownToHtmlEx(szMarkdown, szBulletPrefixes, bAllowRawHtml, 2, szHtml, cchHtml);
	}
}
