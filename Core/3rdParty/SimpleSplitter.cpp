//
//  CSimpleSplitter
//
//  Splitter window with CWnd-derived panes
//  (C) Robert A. T. K�ldy <kaldy@matfyz.cz>
//  last updated on 24.3.2004

#include "stdafx.h"
#include "SimpleSplitter.h"

///////////////////////////////////////////////////////////////////////////////////////

#define FULL_SIZE 32768

///////////////////////////////////////////////////////////////////////////////////////

inline int MulDivRound(int x, int mul, int div)
{
	return (x * mul + div / 2) / div;
}

///////////////////////////////////////////////////////////////////////////////////////

CSimpleSplitter::CSimpleSplitter(int nNumPanes, SS_ORIENTATION nOrientation, int nMinSize, int nBarThickness)
	:
	m_nOrientation(nOrientation),
	m_nMinSize(nMinSize), 
	m_nBarThickness(nBarThickness),
	m_nTrackIndex(0),
	m_nTracker(0),
	m_nTrackerMouseOffset(0),
	m_crBar(::GetSysColor(COLOR_BTNFACE)),
	m_crBarBack(CLR_NONE),
	m_bResizable(TRUE)
{
	ASSERT(nNumPanes >= 0);
	ASSERT(nOrientation == SSP_HORZ || nOrientation == SSP_VERT);
	ASSERT(nMinSize >= 0);
	ASSERT(nBarThickness >= 0);
		
	InitialisePanes(nNumPanes);
}

CSimpleSplitter::~CSimpleSplitter()
{
}

BEGIN_MESSAGE_MAP(CSimpleSplitter, CWnd)
	//{{AFX_MSG_MAP(CSimpleSplitter)
	ON_WM_PAINT()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_SIZE()
	ON_WM_NCCREATE()
	ON_WM_WINDOWPOSCHANGING()
	ON_WM_CREATE()
	ON_WM_SETCURSOR()
	//}}AFX_MSG_MAP
	ON_REGISTERED_MESSAGE(WM_SS_DRAWSPLITBAR, OnDrawSplitBar)
	ON_REGISTERED_MESSAGE(WM_SS_NOTIFYSPLITCHANGE, OnSplitChange)
END_MESSAGE_MAP()

void CSimpleSplitter::InitialisePanes(int nNumPanes)
{
	if (nNumPanes > 0)
	{
		m_aPanes.SetSize(nNumPanes);
		m_aPaneSizes.SetSize(nNumPanes);
		m_aOrgPaneSizes.SetSize(nNumPanes + 1);

		m_aBarVisible.SetSize(max(0, nNumPanes - 1));

		for (int nBar = 0; nBar < m_aBarVisible.GetSize(); nBar++)
			m_aBarVisible[nBar] = TRUE;

		int total = 0;
		for (int i = 0; i < nNumPanes - 1; i++)			// default, set equal size to all panes
		{
			m_aPaneSizes[i] = ((FULL_SIZE + (nNumPanes / 2)) / nNumPanes);
			total += m_aPaneSizes[i];
		}
		m_aPaneSizes[nNumPanes - 1] = FULL_SIZE - total;
	}
	else
	{
		ClearPanes();
	}
}

BOOL CSimpleSplitter::Create(CWnd* pParent, UINT nID)
{
	return Create(m_nOrientation, pParent, nID);
}

BOOL CSimpleSplitter::Create(SS_ORIENTATION nOrientation, CWnd* pParent, UINT nID)
{
	ASSERT(pParent);

	m_nOrientation = nOrientation;

	CRect rClient;
	pParent->GetClientRect(rClient);

	return CWnd::Create(NULL, NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, rClient, pParent, nID, NULL);
}

BOOL CSimpleSplitter::CreatePane(int nIndex, CWnd* pPaneWnd, DWORD dwStyle, DWORD dwExStyle, LPCTSTR lpszClassName)
{
	ASSERT((nIndex >= 0) && (nIndex < m_aPanes.GetSize()));

	CRect rPane;
	GetPaneRect(nIndex, rPane);
	
	dwStyle |= (WS_CHILD | WS_VISIBLE);

	if (!pPaneWnd->CreateEx(dwExStyle, lpszClassName, NULL, dwStyle, rPane, this, AFX_IDW_PANE_FIRST + nIndex))
		return FALSE;

	m_aPanes[nIndex] = pPaneWnd;
	return TRUE;
}

BOOL CSimpleSplitter::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	CPoint point(::GetMessagePos());
	ScreenToClient(&point);

	if (HitTestBar(point) != -1)
	{
		HCURSOR cursor = AfxGetApp()->LoadCursor(IsHorz() ? AFX_IDC_HSPLITBAR : AFX_IDC_VSPLITBAR);

		if (cursor == NULL)
			cursor = ::LoadCursor(0, IsHorz() ? IDC_SIZEWE : IDC_SIZENS);

		if (cursor)
		{
			SetCursor(cursor);
			return TRUE;
		}
	}
	
	return CWnd::OnSetCursor(pWnd, nHitTest, message);
}

void CSimpleSplitter::SetPaneCount(int nCount)
{
	InitialisePanes(nCount);
}

void CSimpleSplitter::ClearPanes()
{
	m_aPanes.RemoveAll();
	m_aPaneSizes.RemoveAll();
	m_aOrgPaneSizes.RemoveAll();
	m_aBarVisible.RemoveAll();
}

void CSimpleSplitter::SetPane(int nIndex, CWnd* pPaneWnd)
{
	ASSERT((nIndex >= 0) && (nIndex < m_aPanes.GetSize()));
	ASSERT(!pPaneWnd || ::IsWindow(pPaneWnd->m_hWnd));

	m_aPanes[nIndex] = pPaneWnd;
	
	ResizePaneWindow(nIndex);
}

CWnd* CSimpleSplitter::GetPane(int nIndex) const
{
	ASSERT((nIndex >= 0) && (nIndex < m_aPanes.GetSize()));
	return m_aPanes[nIndex];
}

int CSimpleSplitter::FindPane(CWnd* pPaneWnd) const
{
	for (int i = 0; i < m_aPanes.GetSize(); i++)
	{
		if (pPaneWnd == m_aPanes[i])
			return i;
	}
	return -1;
}

void CSimpleSplitter::SetActivePane(int nIndex)
{
	ASSERT((nIndex >= 0) && (nIndex < m_aPanes.GetSize()));
	m_aPanes[nIndex]->SetFocus();
}

CWnd* CSimpleSplitter::GetActivePane(int* pIndex) const
{
	for (int i = 0; i < m_aPanes.GetSize(); i++)
	{
		if (CWnd::GetFocus() == m_aPanes[i])
		{
			*pIndex = i;
			return m_aPanes[i];
		}
	}
	return NULL;
}

void CSimpleSplitter::SetRelativePaneSizes(const int sizes[], BOOL bRecalcLayout)
{
	int i, total = 0, total_in = 0;
	
	for (i = 0; i < m_aPanes.GetSize(); i++)
	{
		ASSERT(sizes[i] >= 0);
		total += sizes[i];
	}

	if (total > 0)
	{
		for (i = 0; i < m_aPanes.GetSize() - 1; i++)
		{
			m_aPaneSizes[i] = MulDivRound(sizes[i], FULL_SIZE, total);
			total_in += m_aPaneSizes[i];
		}
		m_aPaneSizes[m_aPanes.GetSize() - 1] = FULL_SIZE - total_in;
	}
	
	if (bRecalcLayout)
		RecalcLayout();
}

void CSimpleSplitter::SetRelativePaneSizes(const CArray<int, int&>& aSizes, BOOL bRecalcLayout)
{
	ASSERT(aSizes.GetSize() == m_aPaneSizes.GetSize());

	SetRelativePaneSizes(aSizes.GetData(), bRecalcLayout);
}

int CSimpleSplitter::GetRelativePaneSizes(CArray<int, int&>& aSizes) const
{
	aSizes.Copy(m_aPaneSizes);

	return aSizes.GetSize();
}

void CSimpleSplitter::GetPaneRect(int nIndex, CRect& rPane, const CWnd* pWndRelativeTo) const
{
	ASSERT(nIndex >= 0 && nIndex < m_aPanes.GetSize());
	GetClientRect(&rPane);

	if (IsHorz())
	{
		rPane.left = m_aOrgPaneSizes[nIndex];
		rPane.right = m_aOrgPaneSizes[nIndex + 1] - GetBarThickness(nIndex);
	}
	else
	{
		rPane.top = m_aOrgPaneSizes[nIndex];
		rPane.bottom = m_aOrgPaneSizes[nIndex + 1] - GetBarThickness(nIndex);
	}

	if (pWndRelativeTo)
	{
		ClientToScreen(rPane);
		pWndRelativeTo->ScreenToClient(rPane);
	}
}

void CSimpleSplitter::GetBarRect(int nIndex, CRect& rBar, const CWnd* pWndRelativeTo) const
{
	ASSERT(nIndex >= 0 && nIndex < m_aPanes.GetSize());
	GetPaneRect(nIndex, rBar, pWndRelativeTo);

	if (IsHorz())
	{
		rBar.left = rBar.right;
		rBar.right += GetBarThickness(nIndex);
	}
	else
	{
		rBar.top = rBar.bottom;
		rBar.bottom += GetBarThickness(nIndex);
	}
}

void CSimpleSplitter::SetBarBackgroundColor(COLORREF crBack)
{
	if (crBack != m_crBarBack)
	{
		m_crBarBack = crBack;

		if (GetSafeHwnd())
			Invalidate();
	}
}

void CSimpleSplitter::SetBarColor(COLORREF crBar)
{
	// Make sure color is always set
	if (crBar == CLR_NONE)
		crBar = ::GetSysColor(COLOR_BTNFACE);

	if (crBar != m_crBar)
	{
		m_crBar = crBar;

		if (GetSafeHwnd())
			Invalidate();
	}
}

int CSimpleSplitter::GetBarThickness(int /*nBar*/) const
{
	return m_nBarThickness;
}

void CSimpleSplitter::SetBarVisible(int nBar, BOOL bVisible)
{
	if ((nBar < 0) || (nBar >= m_aBarVisible.GetSize()))
		return;

	if (m_aBarVisible[nBar] != bVisible)
	{
		m_aBarVisible[nBar] = bVisible;

		if (GetSafeHwnd())
			RecalcLayout();
	}
}

BOOL CSimpleSplitter::IsBarVisible(int nBar) const
{
	if ((nBar < 0) || (nBar >= m_aBarVisible.GetSize()))
		return FALSE;

	return m_aBarVisible[nBar];
}

// CSimpleSplitter protected

void CSimpleSplitter::RecalcLayout()
{
	if (!GetPaneCount())
		return;

	int i, remain, remain_new = 0;
	bool bGrow = true;
	CRect rClient;

	GetClientRect(rClient);
	int size_sum = IsHorz() ? rClient.Width() : rClient.Height();

	if (!size_sum)
		return;

	int nTotalBarThickness = 0;

	for (i = 0; i < m_aPanes.GetSize() - 1; i++)
	{
		int nThickness = GetBarThickness(i);
		nTotalBarThickness += nThickness;
		size_sum -= nThickness;
	}

	// adjust sizes on the beginning
	// and while we have grow-ed something	
	while (bGrow)									
	{												
		bGrow = false;
		remain = remain_new = FULL_SIZE;

		// grow small panes to minimal size
		for (i = 0; i < m_aPanes.GetSize(); i++)				
		{
			if (MulDivRound(m_aPaneSizes[i], size_sum, FULL_SIZE) <= m_nMinSize)
			{
				remain -= m_aPaneSizes[i];
				if (MulDivRound(m_aPaneSizes[i], size_sum, FULL_SIZE) < m_nMinSize)
				{
					if (m_nMinSize > size_sum)
						m_aPaneSizes[i] = FULL_SIZE;
					else
						m_aPaneSizes[i] = MulDivRound(m_nMinSize, FULL_SIZE, size_sum);
					bGrow = true;
				}
				remain_new -= m_aPaneSizes[i];
			}
		}
		
		// if there isn't place to all panes
		// set the minimal size to the leftmost/topmost							
		// and set zero size to the remaining		
		if (remain_new <= 0)		
		{										
			remain = FULL_SIZE;					
		
			for (i = 0; i < m_aPanes.GetSize(); i++)
			{
				if (size_sum == 0)
					m_aPaneSizes[i] = 0;
				else
					m_aPaneSizes[i] = MulDivRound(m_nMinSize, FULL_SIZE, size_sum);
			
				if (m_aPaneSizes[i] > remain)
					m_aPaneSizes[i] = remain;
				
				remain -= m_aPaneSizes[i];
			}
			break;
		}
		
		// adjust other pane sizes, if we have growed some
		if (remain_new != FULL_SIZE)				
		{
			for (i = 0; i < m_aPanes.GetSize(); i++)
			{
				if (MulDivRound(m_aPaneSizes[i], size_sum, FULL_SIZE) != m_nMinSize)
					m_aPaneSizes[i] = MulDivRound(m_aPaneSizes[i], remain_new, remain);
			}
		}
	}

	// calculate positions (in pixels) from relative sizes
	m_aOrgPaneSizes[0] = 0;									

	for (i = 0; i < m_aPanes.GetSize() - 1; i++)
		m_aOrgPaneSizes[i + 1] = m_aOrgPaneSizes[i] + MulDivRound(m_aPaneSizes[i], size_sum, FULL_SIZE) + GetBarThickness(i);

	m_aOrgPaneSizes[m_aPanes.GetSize()] = size_sum + nTotalBarThickness + m_nBarThickness;

	ResizePaneWindows();
}

void CSimpleSplitter::ResizePaneWindows()
{
	// Resize child windows and splitters first so nested layouts have applied
	// the new geometry before the parent is notified about panes we do not own
	for (int i = 0; i < m_aPanes.GetSize(); i++)
	{
		if (m_aPanes[i])
			ResizePaneWindow(i);
	}

	for (int i = 0; i < m_aPanes.GetSize(); i++)
	{
		if (!m_aPanes[i])
			ResizePaneWindow(i);
	}

	// While the user is dragging, the panes repaint piecemeal and the partial
	// frames are visible; compose the task-view pane offscreen and blit it once so
	// a whole frame is shown per mouse move. Outside a drag the normal paint path
	// is fine and cheaper.
	if (GetCapture() == this)
		DoubleBufferPanes();

	Invalidate(TRUE);
}

namespace
{
	BOOL CALLBACK EnumFindTaskViewProc(HWND hWnd, LPARAM lParam)
	{
		TCHAR szClass[64] = { 0 };
		::GetClassName(hWnd, szClass, 63);

		if ((lstrcmpi(szClass, _T("SysTreeView32")) == 0) ||
			(lstrcmpi(szClass, _T("SysListView32")) == 0))
		{
			*((BOOL*)lParam) = TRUE;
			return FALSE;
		}

		return TRUE;
	}
}

BOOL CSimpleSplitter::PaneHasTaskView(CWnd* pPane) const
{
	if (!pPane || !pPane->GetSafeHwnd())
		return FALSE;

	BOOL bFound = FALSE;
	::EnumChildWindows(pPane->GetSafeHwnd(), EnumFindTaskViewProc, (LPARAM)&bFound);
	return bFound;
}

namespace
{
	BOOL CALLBACK EnumFindRichEditProc(HWND hWnd, LPARAM lParam)
	{
		if (!::IsWindowVisible(hWnd))
			return TRUE;

		TCHAR szClass[64] = { 0 };
		::GetClassName(hWnd, szClass, 63);

		if (lstrcmpi(szClass, _T("RICHEDIT50W")) == 0)
		{
			*((BOOL*)lParam) = TRUE;
			return FALSE;
		}

		return TRUE;
	}
}

BOOL CSimpleSplitter::PaneHasRichEdit(CWnd* pPane) const
{
	if (!pPane || !pPane->GetSafeHwnd())
		return FALSE;

	BOOL bFound = FALSE;
	::EnumChildWindows(pPane->GetSafeHwnd(), EnumFindRichEditProc, (LPARAM)&bFound);
	return bFound;
}

namespace
{
	BOOL CALLBACK EnumFindBrowserProc(HWND hWnd, LPARAM lParam)
	{
		if (!::IsWindowVisible(hWnd))
			return TRUE;

		TCHAR szClass[64] = { 0 };
		::GetClassName(hWnd, szClass, 63);

		if ((lstrcmpi(szClass, _T("Shell Embedding")) == 0) ||
			(lstrcmpi(szClass, _T("Shell DocObject View")) == 0) ||
			(lstrcmpi(szClass, _T("Internet Explorer_Server")) == 0))
		{
			*((BOOL*)lParam) = TRUE;
			return FALSE;
		}

		return TRUE;
	}
}

BOOL CSimpleSplitter::PaneHasBrowser(CWnd* pPane) const
{
	if (!pPane || !pPane->GetSafeHwnd())
		return FALSE;

	BOOL bFound = FALSE;
	::EnumChildWindows(pPane->GetSafeHwnd(), EnumFindBrowserProc, (LPARAM)&bFound);
	return bFound;
}

void CSimpleSplitter::DoubleBufferPanes()
{
	for (int i = 0; i < m_aPanes.GetSize(); i++)
	{
		CWnd* pPane = m_aPanes[i];

		if (!pPane || !pPane->GetSafeHwnd() || !pPane->IsWindowVisible())
			continue;

		// The task view and the comments rich edit both show partial frames while
		// dragging. The attributes frame does not print faithfully (many child
		// controls), so leave it on the normal path. An embedded browser/ActiveX
		// control (Markdown preview) also does not render through WM_PRINT and
		// would be blitted blank, so leave it on the normal paint path too.
		if (PaneHasBrowser(pPane))
			continue;

		if (!PaneHasTaskView(pPane) && !PaneHasRichEdit(pPane))
			continue;

		// Blit over the whole window (including its non-client border): the 1px
		// border between the blitted client and the split bar is otherwise left
		// stale for a frame
		CRect rcWnd;
		pPane->GetWindowRect(rcWnd);

		if (rcWnd.IsRectEmpty())
			continue;

		HDC hdcWnd = ::GetWindowDC(pPane->GetSafeHwnd());

		if (!hdcWnd)
			continue;

		CDC dcMem;
		BOOL bCreated = dcMem.CreateCompatibleDC(CDC::FromHandle(hdcWnd));

		CBitmap bmpMem;
		BOOL bBmp = (bCreated && bmpMem.CreateCompatibleBitmap(CDC::FromHandle(hdcWnd),
															   rcWnd.Width(), rcWnd.Height()));

		if (bBmp)
		{
			CBitmap* pOldBmp = dcMem.SelectObject(&bmpMem);

			// Paint into the buffer; fill first so any area a control does not print
			// shows windows background rather than uninitialised pixels
			dcMem.FillSolidRect(0, 0, rcWnd.Width(), rcWnd.Height(), ::GetSysColor(COLOR_WINDOW));
			pPane->SendMessage(WM_PRINT, (WPARAM)dcMem.GetSafeHdc(),
							   PRF_CLIENT | PRF_CHILDREN | PRF_ERASEBKGND | PRF_NONCLIENT);

			// Single blit to the pane: one complete frame, no partial repaint
			::BitBlt(hdcWnd, 0, 0, rcWnd.Width(), rcWnd.Height(), dcMem.GetSafeHdc(), 0, 0, SRCCOPY);

			dcMem.SelectObject(pOldBmp);
		}

		::ReleaseDC(pPane->GetSafeHwnd(), hdcWnd);
	}
}

void CSimpleSplitter::ResizePaneWindow(int nPane)
{
	if (m_aPanes[nPane])
	{
		CRect rPane;
		GetPaneRect(nPane, rPane, m_aPanes[nPane]->GetParent());

		m_aPanes[nPane]->MoveWindow(rPane);
	}
	else
	{
		CRect rPane;
		GetPaneRect(nPane, rPane, GetParent()); // Assume our parent is 'their' parent

		GetParent()->SendMessage(WM_SS_NOTIFYSPLITCHANGE, (WPARAM)GetSafeHwnd(), (LPARAM)(LPCRECT)rPane);
	}
}

// CSimpleSplitter messages
LRESULT CSimpleSplitter::OnSplitChange(WPARAM wp, LPARAM lp)
{
	// Forward on
	return GetParent()->SendMessage(WM_SS_NOTIFYSPLITCHANGE, wp, lp);
}

LRESULT CSimpleSplitter::OnDrawSplitBar(WPARAM wp, LPARAM lp)
{
	// Forward on
	return GetParent()->SendMessage(WM_SS_DRAWSPLITBAR, wp, lp);
}

void CSimpleSplitter::OnPaint() 
{
	if (GetPaneCount())
	{
		CPaintDC dc(this);

		// Draw the bars
		for (int i = 0; i < m_aPanes.GetSize() - 1; i++)
		{
			// Get bar rect relative to 'us' because it's 'our' dc
			CRect rBar;
			GetBarRect(i, rBar);

			if (!IsBarVisible(i))
			{
				COLORREF crBack = ((m_crBarBack == CLR_NONE) ? ::GetSysColor(COLOR_BTNFACE) : m_crBarBack);
				dc.FillSolidRect(rBar, crBack);
				continue;
			}

			if (GetParent()->SendMessage(WM_SS_DRAWSPLITBAR, (WPARAM)dc.GetSafeHdc(), (LPARAM)(LPRECT)rBar) == 0)
			{
				dc.FillSolidRect(rBar, m_crBar);
			}
		}
	}
	else
	{
		Default();
	}
}

void CSimpleSplitter::OnSize(UINT nType, int cx, int cy) 
{
	CWnd::OnSize(nType, cx, cy);

	RecalcLayout();
}

int CSimpleSplitter::HitTestBar(CPoint ptClient) const
{
	if (!m_bResizable)
		return -1;

	if (GetPaneCount())
	{
		for (int i = 0; i < m_aPanes.GetSize() - 1; i++)
		{
			if (!IsBarVisible(i))
				continue;

			CRect rBar;
			GetBarRect(i, rBar);

			if (rBar.PtInRect(ptClient))
				return i;
		}
	}

	return -1;
}

void CSimpleSplitter::OnLButtonDown(UINT nFlags, CPoint point) 
{
	CWnd::OnLButtonDown(nFlags, point);

	if (GetPaneCount())
	{
		int nHit = HitTestBar(point);

		if (nHit != -1)
		{
			m_nTrackIndex = (nHit + 1); 
			SetCapture();
		}
		else
		{
			m_nTrackIndex = m_aPanes.GetSize();
		}
		
		m_nTracker = m_aOrgPaneSizes[m_nTrackIndex];
		m_nTrackerMouseOffset = ((IsHorz() ? point.x : point.y) - m_nTracker);
	}
}

void CSimpleSplitter::OnLButtonUp(UINT nFlags, CPoint point) 
{
	CWnd::OnLButtonUp(nFlags, point);

	if (GetCapture() != this) 
		return;
	
	ASSERT(GetPaneCount());

	ReleaseCapture();
	Invalidate(FALSE);
}

void CSimpleSplitter::OnMouseMove(UINT nFlags, CPoint point) 
{
	CWnd::OnMouseMove(nFlags, point);
	
	if (GetCapture() != this) 
		return;

	ASSERT(GetPaneCount());

	m_nTracker = (IsHorz() ? point.x : point.y) - m_nTrackerMouseOffset;
	
	m_nTracker = min(m_nTracker, m_aOrgPaneSizes[m_nTrackIndex + 1] - m_nBarThickness - m_nMinSize);
	m_nTracker = max(m_nTracker, m_aOrgPaneSizes[m_nTrackIndex - 1] + m_nBarThickness + m_nMinSize);

	CRect rClient;
	int size_sum;
	
	GetClientRect(rClient);
	size_sum = IsHorz() ? rClient.Width() : rClient.Height();
	for (int i = 0; i < m_aPanes.GetSize() - 1; i++)
		size_sum -= GetBarThickness(i);
	
	m_aOrgPaneSizes[m_nTrackIndex] = m_nTracker;
	m_aPaneSizes[m_nTrackIndex - 1] = MulDivRound(m_aOrgPaneSizes[m_nTrackIndex] - m_aOrgPaneSizes[m_nTrackIndex - 1] - m_nBarThickness, FULL_SIZE, size_sum);
	m_aPaneSizes[m_nTrackIndex]     = MulDivRound(m_aOrgPaneSizes[m_nTrackIndex + 1] - m_aOrgPaneSizes[m_nTrackIndex] - m_nBarThickness, FULL_SIZE, size_sum);

	ResizePaneWindows();
	UpdateWindow();
}

BOOL CSimpleSplitter::OnNcCreate(LPCREATESTRUCT lpCreateStruct) 
{
	if (!CWnd::OnNcCreate(lpCreateStruct))
		return FALSE;

	CWnd* pParent = GetParent();
	ASSERT_VALID(pParent);
	pParent->ModifyStyleEx(WS_EX_CLIENTEDGE, 0, SWP_DRAWFRAME);

	return TRUE;
}

void CSimpleSplitter::OnWindowPosChanging(WINDOWPOS FAR* lpwndpos) 
{
	lpwndpos->flags |= SWP_NOCOPYBITS;
	CWnd::OnWindowPosChanging(lpwndpos);
}








