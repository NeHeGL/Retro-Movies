#include "AppWindow.h"
#include <windowsx.h>
#include <algorithm>

LRESULT AppWindow::HandleGrid(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch(msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc=BeginPaint(hwnd,&ps);
        RECT cr2; GetClientRect(hwnd,&cr2);
        int w=cr2.right-cr2.left, h=cr2.bottom-cr2.top;
        // Double-buffer to eliminate flicker
        HDC memDC=CreateCompatibleDC(hdc);
        HBITMAP memBm=CreateCompatibleBitmap(hdc,w,h);
        HBITMAP oldBm=(HBITMAP)SelectObject(memDC,memBm);
        PaintGrid(memDC,hwnd);
        BitBlt(hdc,0,0,w,h,memDC,0,0,SRCCOPY);
        SelectObject(memDC,oldBm);
        DeleteObject(memBm);
        DeleteDC(memDC);
        EndPaint(hwnd,&ps); return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_VSCROLL: {
        SCROLLINFO si{}; si.cbSize=sizeof(si); si.fMask=SIF_ALL;
        GetScrollInfo(hwnd,SB_VERT,&si);
        int old2=si.nPos;
        switch(LOWORD(wp)){
        case SB_LINEUP:        si.nPos-=40; break;
        case SB_LINEDOWN:      si.nPos+=40; break;
        case SB_PAGEUP:        si.nPos-=si.nPage; break;
        case SB_PAGEDOWN:      si.nPos+=si.nPage; break;
        case SB_THUMBTRACK:    si.nPos=si.nTrackPos; break;
        case SB_THUMBPOSITION: si.nPos=si.nTrackPos; break;
        }
        si.nPos=std::max(0,std::min(si.nPos,(int)(si.nMax-(int)si.nPage)));
        si.fMask=SIF_POS; SetScrollInfo(hwnd,SB_VERT,&si,TRUE);
        m_scrollPos=si.nPos;
        if(si.nPos!=old2) InvalidateRect(hwnd,nullptr,FALSE);
        return 0;
    }
    case WM_MOUSEWHEEL: {
        int delta=GET_WHEEL_DELTA_WPARAM(wp);
        SCROLLINFO si{}; si.cbSize=sizeof(si); si.fMask=SIF_ALL;
        GetScrollInfo(hwnd,SB_VERT,&si);
        si.nPos-=(delta/WHEEL_DELTA)*100;
        si.nPos=std::max(0,std::min(si.nPos,(int)(si.nMax-(int)si.nPage)));
        si.fMask=SIF_POS; SetScrollInfo(hwnd,SB_VERT,&si,TRUE);
        m_scrollPos=si.nPos;
        InvalidateRect(hwnd,nullptr,FALSE); return 0;
    }
    case WM_MOUSEMOVE: {
        int mx2=GET_X_LPARAM(lp), my2=GET_Y_LPARAM(lp);
        RECT cr; GetClientRect(hwnd,&cr);
        int gw=cr.right-cr.left, oldH=m_hoverCard;
        int movieIdx=-1;
        HitTestCard(mx2,my2,gw,m_scrollPos,movieIdx);
        m_hoverCard=movieIdx;
        if(m_hoverCard!=oldH) InvalidateRect(hwnd,nullptr,FALSE);
        TRACKMOUSEEVENT tme{sizeof(tme),TME_LEAVE,hwnd,0};
        TrackMouseEvent(&tme); return 0;
    }
    case WM_MOUSELEAVE:
        if(m_hoverCard!=-1){m_hoverCard=-1;InvalidateRect(hwnd,nullptr,FALSE);} return 0;
    case WM_LBUTTONDOWN: {
        int mx2=GET_X_LPARAM(lp), my2=GET_Y_LPARAM(lp);
        RECT cr; GetClientRect(hwnd,&cr);
        int gw=cr.right-cr.left;
        int movieIdx=-1;
        HitTestCard(mx2,my2,gw,m_scrollPos,movieIdx);
        if(movieIdx>=0){
            // Single click on any card → open the watched/rating/comment dialog
            ShowWatchedDialog(movieIdx);
        } else {
            // Clicked empty space — deselect
            if(m_selectedIdx>=0){
                m_selectedIdx=-1;
                InvalidateRect(hwnd,nullptr,FALSE);
            }
        }
        SetFocus(hwnd);
        return 0;
    }
    case WM_RBUTTONDOWN: {
        int mx2=GET_X_LPARAM(lp), my2=GET_Y_LPARAM(lp);
        RECT cr; GetClientRect(hwnd,&cr);
        int movieIdx=-1;
        HitTestCard(mx2,my2,cr.right-cr.left,m_scrollPos,movieIdx);
        if(movieIdx>=0){
            m_selectedIdx=movieIdx;
            int tmdbId=m_movies[movieIdx].tmdb_id;
            // Show context menu
            POINT pt{mx2,my2}; ClientToScreen(hwnd,&pt);
            HMENU hMenu=CreatePopupMenu();
            bool isWatched=m_watched.count(tmdbId)>0;
            bool isSkip=m_skipping.count(tmdbId)>0;
            AppendMenuW(hMenu, MF_STRING|(isWatched?MF_CHECKED:0), 1, L"✔ Watched");
            AppendMenuW(hMenu, MF_STRING|(isSkip?MF_CHECKED:0),    2, L"✖ Not Interested");
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(hMenu, MF_STRING, 3, L"Clear");
            int cmd=TrackPopupMenu(hMenu,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr);
            DestroyMenu(hMenu);
            switch(cmd){
            case 1:
                if(isWatched) m_watched.erase(tmdbId);
                else { m_watched.insert(tmdbId); m_skipping.erase(tmdbId); }
                break;
            case 2:
                if(isSkip) m_skipping.erase(tmdbId);
                else { m_skipping.insert(tmdbId); m_watched.erase(tmdbId); }
                break;
            case 3:
                m_watched.erase(tmdbId); m_skipping.erase(tmdbId);
                break;
            }
            HighlightRatingButtons();
            InvalidateRect(hwnd,nullptr,FALSE);
            UpdateStats();
            SaveUserData();
        }
        return 0;
    }
    case WM_SIZE: {
        RECT cr; GetClientRect(hwnd,&cr);
        int totalH=GridTotalHeight(cr.right-cr.left), viewH=cr.bottom-cr.top;
        SCROLLINFO si{}; si.cbSize=sizeof(si); si.fMask=SIF_RANGE|SIF_PAGE;
        si.nMin=0; si.nMax=totalH; si.nPage=viewH;
        SetScrollInfo(hwnd,SB_VERT,&si,TRUE);
        InvalidateRect(hwnd,nullptr,FALSE); return 0;
    }
    case WM_KEYDOWN: {
        if(m_selectedIdx<0) return 0;
        int tmdbId=m_movies[m_selectedIdx].tmdb_id;
        bool changed=false;
        if(wp=='W'||wp==VK_RETURN){
            if(m_watched.count(tmdbId)) m_watched.erase(tmdbId);
            else { m_watched.insert(tmdbId); m_skipping.erase(tmdbId); }
            changed=true;
        } else if(wp==VK_DELETE||wp=='X'){
            if(m_skipping.count(tmdbId)) m_skipping.erase(tmdbId);
            else { m_skipping.insert(tmdbId); m_watched.erase(tmdbId); }
            changed=true;
        }
        if(changed){ HighlightRatingButtons(); InvalidateRect(hwnd,nullptr,FALSE); UpdateStats(); SaveUserData(); }
        return 0;
    }
    case WM_CREATE:
        // Timer to retry poster downloads — 500ms is plenty, avoids hammering paint
        SetTimer(hwnd, 1, 500, nullptr);
        // Accept keyboard input
        SetFocus(hwnd);
        return 0;
    case WM_TIMER:
        if(wp==1) InvalidateRect(hwnd,nullptr,FALSE); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

LRESULT AppWindow::HandleMsg(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        CreateControls();
        { RECT rc; GetClientRect(hwnd,&rc); DoLayout(rc.right,rc.bottom); }
        return 0;
    case WM_SIZE:
        DoLayout(LOWORD(lp),HIWORD(lp)); return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc=BeginPaint(hwnd,&ps);
        RECT cr; GetClientRect(hwnd,&cr);
        // Header
        RECT hdr{0,0,cr.right,HEADER_H};
        PaintHeader(hdc,hdr);
        // Toolbar
        RECT tbr{0,HEADER_H,cr.right,HEADER_H+TOOLBAR_H};
        PaintToolbar(hdc,tbr);
        // Search bar background
        RECT sbr{0,HEADER_H+TOOLBAR_H,cr.right,HEADER_H+TOOLBAR_H+SEARCH_H};
        HBRUSH sbbr=CreateSolidBrush(RGB(17,17,26)); FillRect(hdc,&sbr,sbbr); DeleteObject(sbbr);
        // Draw pill
        {
            int editPillH=36, mw2=cr.right;
            int editW=(mw2-80)<700?(mw2-80):700;
            int editX=(mw2-editW)/2;
            int pillY=HEADER_H+TOOLBAR_H+(SEARCH_H-editPillH)/2;
            RECT pillRect{editX,pillY,editX+editW,pillY+editPillH};
            HBRUSH rb=CreateSolidBrush(RGB(22,24,44));
            HPEN rp=CreatePen(PS_SOLID,1,RGB(60,65,105));
            HPEN op=(HPEN)SelectObject(hdc,rp); HBRUSH ob=(HBRUSH)SelectObject(hdc,rb);
            RoundRect(hdc,pillRect.left,pillRect.top,pillRect.right,pillRect.bottom,editPillH,editPillH);
            SelectObject(hdc,op); SelectObject(hdc,ob); DeleteObject(rb); DeleteObject(rp);
        }
        EndPaint(hwnd,&ps); return 0;
    }
    case WM_COMMAND: {
        int id=LOWORD(wp);
        if(id==IDC_SEARCH_EDIT&&HIWORD(wp)==EN_CHANGE){OnSearchChange();return 0;}
        if(id==IDC_SEARCH_EDIT&&(HIWORD(wp)==EN_SETFOCUS||HIWORD(wp)==EN_KILLFOCUS)){
            RECT cr2; GetClientRect(hwnd,&cr2);
            RECT searchArea{0,HEADER_H+TOOLBAR_H,cr2.right,HEADER_H+TOOLBAR_H+SEARCH_H};
            InvalidateRect(hwnd,&searchArea,FALSE); return 0;
        }
        switch(id){
        case IDC_VIEW_GENRE:    SetViewMode(ViewMode::ByGenre);   return 0;
        case IDC_VIEW_AZ:       SetViewMode(ViewMode::ByAZ);      return 0;
        case IDC_VIEW_YEAR_NEW: SetViewMode(ViewMode::ByYearNew); return 0;
        case IDC_VIEW_YEAR_OLD: SetViewMode(ViewMode::ByYearOld); return 0;
        case IDC_VIEW_REVENUE:  SetViewMode(ViewMode::ByRevenue); return 0;
        }
        return 0;
    }
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* dis=(DRAWITEMSTRUCT*)lp;
        if(dis->CtlType!=ODT_BUTTON) break;
        bool active=(GetWindowLongPtrW(dis->hwndItem,GWLP_USERDATA)==1);
        HDC hdc=dis->hDC; RECT rc=dis->rcItem;
        bool pressed=(dis->itemState&ODS_SELECTED)!=0;
        COLORREF bgCol=active?RGB(255,107,53):(pressed?RGB(40,40,70):RGB(26,26,46));
        HBRUSH bgBr=CreateSolidBrush(bgCol); FillRect(hdc,&rc,bgBr); DeleteObject(bgBr);
        COLORREF brdCol=active?RGB(255,130,70):RGB(50,55,90);
        HPEN brdPen=CreatePen(PS_SOLID,1,brdCol);
        HPEN oldPen=(HPEN)SelectObject(hdc,brdPen);
        HBRUSH oldBr=(HBRUSH)SelectObject(hdc,GetStockObject(NULL_BRUSH));
        RoundRect(hdc,rc.left,rc.top,rc.right,rc.bottom,10,10);
        SelectObject(hdc,oldPen); SelectObject(hdc,oldBr); DeleteObject(brdPen);
        wchar_t txt[128]={}; GetWindowTextW(dis->hwndItem,txt,128);
        SetBkMode(hdc,TRANSPARENT);
        SetTextColor(hdc,active?RGB(255,255,255):RGB(160,165,210));
        SelectObject(hdc,m_fontSmall);
        DrawTextW(hdc,txt,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
        return TRUE;
    }
    case WM_CTLCOLOREDIT: {
        HDC hdc=(HDC)wp;
        HWND hEdit=(HWND)lp;
        SetTextColor(hdc,RGB(210,215,245));
        SetBkColor(hdc,RGB(22,24,44));
        static HBRUSH editBr=CreateSolidBrush(RGB(22,24,44));
        // When edit is empty, set cue banner text color to a visible muted tone
        if(hEdit==m_hSearch && GetWindowTextLengthW(hEdit)==0){
            SetTextColor(hdc,RGB(110,115,165));
        }
        return (LRESULT)editBr;
    }
    case WM_POSTER_READY:
        if(m_hGrid) InvalidateRect(m_hGrid,nullptr,FALSE); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_DESTROY:
        SaveUserData();
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
