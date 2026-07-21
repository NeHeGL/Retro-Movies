#include "AppWindow.h"
#include <windowsx.h>

// ── Button highlight helper ──────────────────────────────────────────────────
static void StyleBtn(HWND b, bool active) {
    SetWindowLongPtrW(b, GWLP_USERDATA, active ? 1 : 0);
    InvalidateRect(b, nullptr, FALSE);
}
void AppWindow::HighlightViewButton(ViewMode vm) {
    int ids[]={IDC_VIEW_GENRE,IDC_VIEW_AZ,IDC_VIEW_YEAR_NEW,IDC_VIEW_YEAR_OLD,IDC_VIEW_REVENUE};
    ViewMode vms[]={ViewMode::ByGenre,ViewMode::ByAZ,ViewMode::ByYearNew,ViewMode::ByYearOld,ViewMode::ByRevenue};
    for(int i=0;i<5;++i){HWND b=GetDlgItem(m_hWnd,ids[i]);if(b)StyleBtn(b,vms[i]==vm);}
}
// ── DoLayout ─────────────────────────────────────────────────────────────────
void AppWindow::DoLayout(int cx, int cy) {
    int mw = cx, mx = 0;

    // Toolbar: 5 view buttons centered in the toolbar
    int tbY = HEADER_H + (TOOLBAR_H - BTN_H) / 2;
    int viewIDs[]={IDC_VIEW_GENRE,IDC_VIEW_AZ,IDC_VIEW_YEAR_NEW,IDC_VIEW_YEAR_OLD,IDC_VIEW_REVENUE};
    int viewW[]  ={100, 70, 110, 110, 100};
    int gap8 = 8;
    int totalBtnW = 0;
    for(int i=0;i<5;++i) totalBtnW += viewW[i];
    totalBtnW += gap8 * 4; // 4 gaps between 5 buttons
    int bx = (cx - totalBtnW) / 2; // start x to center the button group
    for(int i=0;i<5;++i){
        HWND b=GetDlgItem(m_hWnd,viewIDs[i]);
        if(b){SetWindowPos(b,nullptr,bx,tbY,viewW[i],BTN_H,SWP_NOZORDER); bx+=viewW[i]+gap8;}
    }

    // Search edit: centered pill below toolbar
    int editPillH = 36;
    int editFontH = 20;
    int editW = (mw - 80) < 700 ? (mw - 80) : 700;
    int editX = mx + (mw - editW) / 2;
    int pillY = HEADER_H + TOOLBAR_H + (SEARCH_H - editPillH) / 2;
    int editY = pillY + (editPillH - editFontH) / 2 + 1;
    SetWindowPos(m_hSearch,nullptr,editX+16,editY,editW-32,editFontH,SWP_NOZORDER);
    SendMessageW(m_hSearch, EM_SETMARGINS, EC_LEFTMARGIN|EC_RIGHTMARGIN, MAKELONG(4,4));

    // Grid panel — below header + toolbar + search bar
    int gridTop = HEADER_H + TOOLBAR_H + SEARCH_H;
    int gridH = cy - gridTop; if(gridH<10)gridH=10;
    SetWindowPos(m_hGrid,nullptr,mx,gridTop,mw,gridH,SWP_NOZORDER);

    // Update scroll range
    if(m_hGrid){
        RECT cr; GetClientRect(m_hGrid,&cr);
        int totalH=GridTotalHeight(cr.right-cr.left), viewH=cr.bottom-cr.top;
        SCROLLINFO si{}; si.cbSize=sizeof(si); si.fMask=SIF_RANGE|SIF_PAGE;
        si.nMin=0; si.nMax=totalH; si.nPage=viewH;
        SetScrollInfo(m_hGrid,SB_VERT,&si,TRUE);
    }
}

// ── PaintHeader ───────────────────────────────────────────────────────────────
void AppWindow::PaintHeader(HDC hdc, RECT rc) {
    HBRUSH br=CreateSolidBrush(RGB(15,15,30)); FillRect(hdc,&rc,br); DeleteObject(br);
    SetBkMode(hdc,TRANSPARENT);
    HFONT bigFont=CreateFontW(32,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HFONT old=(HFONT)SelectObject(hdc,bigFont);
    SetTextColor(hdc,RGB(255,200,80));   // warm amber-gold to echo the orange accent
    RECT tr{rc.left+16,rc.top+6,rc.right-16,rc.top+HEADER_H-24};
    DrawTextW(hdc,L"\U0001F3AC  Retro Movie Night Advisor",-1,&tr,DT_CENTER|DT_SINGLELINE|DT_NOPREFIX|DT_VCENTER);
    SelectObject(hdc,old); DeleteObject(bigFont);
    HFONT subFont=CreateFontW(13,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    old=(HFONT)SelectObject(hdc,subFont);
    SetTextColor(hdc,RGB(140,145,190));
    RECT sr{rc.left+16,rc.bottom-20,rc.right-16,rc.bottom-4};
    DrawTextW(hdc,L"Find the perfect retro film for family movie night \u2014 70s through 2010s",
        -1,&sr,DT_CENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    // Author credit — right-aligned just above the orange divider
    SetTextColor(hdc,RGB(80,84,120));
    RECT cr{rc.left+16,rc.bottom-20,rc.right-12,rc.bottom-4};
    DrawTextW(hdc,L"Jeff Molofee (NeHe) \u00A9 2026",
        -1,&cr,DT_RIGHT|DT_SINGLELINE|DT_NOPREFIX|DT_VCENTER);
    SelectObject(hdc,old); DeleteObject(subFont);
    HPEN divPen=CreatePen(PS_SOLID,2,RGB(255,107,53));
    HPEN oldPen=(HPEN)SelectObject(hdc,divPen);
    MoveToEx(hdc,rc.left,rc.bottom,nullptr); LineTo(hdc,rc.right,rc.bottom);
    SelectObject(hdc,oldPen); DeleteObject(divPen);
}

// ── PaintToolbar ──────────────────────────────────────────────────────────────
void AppWindow::PaintToolbar(HDC hdc, RECT rc) {
    FillRect(hdc,&rc,m_brToolbar);
    // Bottom divider
    HPEN pen=CreatePen(PS_SOLID,1,RGB(35,38,60));
    HPEN op=(HPEN)SelectObject(hdc,pen);
    MoveToEx(hdc,rc.left,rc.bottom-1,nullptr); LineTo(hdc,rc.right,rc.bottom-1);
    SelectObject(hdc,op); DeleteObject(pen);
}

// ── PaintSectionHeader ────────────────────────────────────────────────────────
void AppWindow::PaintSectionHeader(HDC hdc, const std::wstring& name, RECT rc) {
    SetBkMode(hdc,TRANSPARENT);
    HFONT old=(HFONT)SelectObject(hdc,m_fontTitle);
    SetTextColor(hdc,RGB(255,220,0)); // bright yellow — stands out against dark bg
    RECT tr{rc.left+4,rc.top+8,rc.right,rc.bottom};
    DrawTextW(hdc,name.c_str(),-1,&tr,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX);

    // Underline — slightly warm tint to complement yellow
    HPEN pen=CreatePen(PS_SOLID,2,RGB(80,70,20));
    HPEN op=(HPEN)SelectObject(hdc,pen);
    MoveToEx(hdc,rc.left,rc.bottom-1,nullptr); LineTo(hdc,rc.right,rc.bottom-1);
    SelectObject(hdc,op); DeleteObject(pen);
    SelectObject(hdc,old);
}

// ── PaintGrid ────────────────────────────────────────────────────────────────
void AppWindow::PaintGrid(HDC hdc, HWND hwnd) {
    RECT cr; GetClientRect(hwnd,&cr);
    int gw=cr.right-cr.left, gh=cr.bottom-cr.top;
    HBRUSH darkBr=CreateSolidBrush(RGB(13,13,26)); FillRect(hdc,&cr,darkBr); DeleteObject(darkBr);

    if(m_sections.empty()){
        SetBkMode(hdc,TRANSPARENT); SelectObject(hdc,m_fontUI);
        SetTextColor(hdc,RGB(80,80,100));
        DrawTextW(hdc,L"No movies match your filters",-1,&cr,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        return;
    }

    int cols=GridCols(gw);

    // Compute section yOffsets
    int yAccum=CARD_MARGIN;
    for(auto& sec:const_cast<std::vector<GenreSection>&>(m_sections)){
        sec.yOffset=yAccum;
        int rows=((int)sec.indices.size()+cols-1)/cols;
        yAccum+=SECTION_H+rows*(CARD_H+CARD_GAP)+CARD_GAP;
    }

    for(int si=0;si<(int)m_sections.size();++si){
        auto& sec=m_sections[si];
        // Section header
        int hdrY=sec.yOffset-m_scrollPos;
        if(hdrY+SECTION_H>=0 && hdrY<gh){
            RECT hr{CARD_MARGIN,hdrY,gw-CARD_MARGIN,hdrY+SECTION_H};
            PaintSectionHeader(hdc,sec.name,hr);
        }
        // Cards
        for(int ci=0;ci<(int)sec.indices.size();++ci){
            RECT cardRect;
            if(!CardRectAt(si,ci,gw,m_scrollPos,cardRect)) continue;
            if(cardRect.bottom<0||cardRect.top>gh) continue;
            int movieIdx=m_filtered[sec.indices[ci]];
            bool hover=(movieIdx==m_hoverCard), sel=(movieIdx==m_selectedIdx);
            PaintCard(hdc,movieIdx,cardRect,hover,sel);
            bool needsLoad=false;
            {std::lock_guard<std::mutex> lk(m_posterMtx);
             needsLoad=!m_posters[movieIdx].tried&&!m_posters[movieIdx].loading;}
            if(needsLoad) RequestPoster(movieIdx);
        }
    }
}

// Helper: draw a soft glow around a rect — thin inner halo fading quickly to bg.
// Uses cubic falloff so it's bright right at the card edge and nearly invisible 2-3px out.
static void DrawGlow(HDC hdc, RECT r, COLORREF glowColor, COLORREF bgColor, int layers) {
    int gr = GetRValue(glowColor), gg = GetGValue(glowColor), gb = GetBValue(glowColor);
    int br = GetRValue(bgColor),   bg2= GetGValue(bgColor),   bb = GetBValue(bgColor);
    HBRUSH nb = (HBRUSH)GetStockObject(NULL_BRUSH);
    for (int i = 1; i <= layers; ++i) {
        // t goes from 1.0 (i=1, inner) to 0.0 (i=layers, outer)
        double t = 1.0 - (double)i / (double)(layers + 1);
        t = t * t * t; // cubic falloff — very sharp, glow hugs the card tightly
        int rr = (int)(gr * t + br * (1.0 - t));
        int rg = (int)(gg * t + bg2* (1.0 - t));
        int rb = (int)(gb * t + bb * (1.0 - t));
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(rr, rg, rb));
        HPEN op  = (HPEN)SelectObject(hdc, pen);
        HBRUSH ob= (HBRUSH)SelectObject(hdc, nb);
        RECT gr2 = {r.left-i, r.top-i, r.right+i, r.bottom+i};
        Rectangle(hdc, gr2.left, gr2.top, gr2.right, gr2.bottom);
        SelectObject(hdc, op); SelectObject(hdc, ob);
        DeleteObject(pen);
    }
}

// ── Helper: draw one mini button in the action bar ───────────────────────────
// emojiColor: if non-zero, overrides text color (used for colored emoji icons)
static void DrawActionBtn(HDC hdc, RECT r, const wchar_t* label, bool active, bool hov, HFONT font,
                          COLORREF emojiColor = 0) {
    COLORREF bg  = active ? RGB(255,107,53) : (hov ? RGB(40,44,72) : RGB(28,28,48));
    COLORREF brd = active ? RGB(255,140,80) : RGB(55,60,95);
    HBRUSH bgBr = CreateSolidBrush(bg);
    FillRect(hdc, &r, bgBr);
    DeleteObject(bgBr);
    HPEN brdPen = CreatePen(PS_SOLID, 1, brd);
    HPEN oldPen = (HPEN)SelectObject(hdc, brdPen);
    HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    RoundRect(hdc, r.left, r.top, r.right, r.bottom, 6, 6);
    SelectObject(hdc, oldPen); SelectObject(hdc, oldBr); DeleteObject(brdPen);
    SetBkMode(hdc, TRANSPARENT);
    COLORREF tc = active ? RGB(255,255,255) : (emojiColor ? emojiColor : RGB(190,195,230));
    SetTextColor(hdc, tc);
    HFONT old = (HFONT)SelectObject(hdc, font);
    DrawTextW(hdc, label, -1, &r, DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    SelectObject(hdc, old);
}

// ── PaintActionBar — draws the rating/watched/comment row inside a card ───────
void AppWindow::PaintActionBar(HDC hdc, int movieIdx, RECT ar) const {
    // ar = ACTIONS_H-tall strip at the bottom of the card (grid-local coords)
    int tid = (movieIdx >= 0 && (size_t)movieIdx < m_movies.size())
              ? m_movies[movieIdx].tmdb_id : -1;
    bool watched = tid >= 0 && m_watched.count(tid) > 0;
    UserRating cur = UserRating::None;
    if (tid >= 0) {
        auto it = m_ratings.find(tid);
        if (it != m_ratings.end()) cur = it->second;
    }
    bool hasComment = tid >= 0 && m_comments.count(tid) > 0 && !m_comments.at(tid).empty();

    // Background strip
    HBRUSH abBr = CreateSolidBrush(RGB(18,18,32));
    FillRect(hdc, &ar, abBr); DeleteObject(abBr);

    // Top divider line
    HPEN divPen = CreatePen(PS_SOLID, 1, RGB(45,48,78));
    HPEN oldPen = (HPEN)SelectObject(hdc, divPen);
    MoveToEx(hdc, ar.left, ar.top, nullptr); LineTo(hdc, ar.right, ar.top);
    SelectObject(hdc, oldPen); DeleteObject(divPen);

    int bh = ACT_BTN_H;
    int by = ar.top + (ACTIONS_H - bh) / 2;
    int x  = ar.left + CARD_PAD;

    // ❤ 👍 👎 🤮 — 4 emoji rating buttons (colored when not active)
    struct { const wchar_t* lbl; UserRating r; COLORREF col; } emojis[] = {
        {L"\u2764",       UserRating::Love,    RGB(220, 60,  60)},   // red heart
        {L"\U0001F44D",   UserRating::Like,    RGB(255,210,  0)},    // yellow thumbs up
        {L"\U0001F44E",   UserRating::Dislike, RGB(255,210,  0)},    // yellow thumbs down
        {L"\U0001F922",   UserRating::Barf,    RGB( 80,200,  80)},   // green barf
    };
    for (auto& e : emojis) {
        RECT br = {x, by, x + ACT_BTN_W, by + bh};
        DrawActionBtn(hdc, br, e.lbl, cur == e.r, false, m_fontEmoji, e.col);
        x += ACT_BTN_W + 3;
    }

    // Gap before Watched
    x += 4;

    // Watched button
    {
        RECT wr = {x, by, x + ACT_WATCH_W, by + bh};
        const wchar_t* wlbl = watched ? L"\u2714 Seen" : L"Watched";
        DrawActionBtn(hdc, wr, wlbl, watched, false, m_fontSmall);
        x += ACT_WATCH_W + 3;
    }

    // Comment button (💬 or ✏ if has comment)
    {
        RECT commr = {x, by, x + ACT_COMM_W, by + bh};
        const wchar_t* clbl = hasComment ? L"\u270F" : L"\U0001F4AC";
        DrawActionBtn(hdc, commr, clbl, hasComment, false, m_fontEmoji);
    }
}

// ── HitTestActions ────────────────────────────────────────────────────────────
ActionHit AppWindow::HitTestActions(int mx, int my, RECT ar) const {
    if (mx < ar.left || mx >= ar.right || my < ar.top || my >= ar.bottom)
        return ActionHit::None;

    int bh = ACT_BTN_H;
    int by = ar.top + (ACTIONS_H - bh) / 2;
    if (my < by || my >= by + bh) return ActionHit::None;

    int x = ar.left + CARD_PAD;
    ActionHit emojiHits[] = { ActionHit::Love, ActionHit::Like, ActionHit::Dislike, ActionHit::Barf };
    for (int i = 0; i < 4; ++i) {
        if (mx >= x && mx < x + ACT_BTN_W) return emojiHits[i];
        x += ACT_BTN_W + 3;
    }
    x += 4; // gap
    if (mx >= x && mx < x + ACT_WATCH_W) return ActionHit::Watched;
    x += ACT_WATCH_W + 3;
    if (mx >= x && mx < x + ACT_COMM_W) return ActionHit::Comment;
    return ActionHit::None;
}

// ── PaintCard ─────────────────────────────────────────────────────────────────
void AppWindow::PaintCard(HDC hdc, int movieIdx, RECT cr, bool hover, bool sel) {
    const Movie& m=m_movies[movieIdx];
    int tmdbId=m.tmdb_id;
    bool watched=m_watched.count(tmdbId)>0;
    bool skip=m_skipping.count(tmdbId)>0;

    // Glow: green = watched, subtle blue = hovered, default = plain dark border
    // "selected" (detail panel) has NO visual change on the card itself
    COLORREF bgColor = RGB(13,13,26); // matches grid background
    if (watched) {
        DrawGlow(hdc, cr, RGB(39,210,100), bgColor, 5);
    } else if (hover) {
        DrawGlow(hdc, cr, RGB(90,110,200), bgColor, 3);
    } else {
        HPEN pen=CreatePen(PS_SOLID,1,RGB(42,42,64));
        HPEN op=(HPEN)SelectObject(hdc,pen);
        HBRUSH ob=(HBRUSH)SelectObject(hdc,GetStockObject(NULL_BRUSH));
        Rectangle(hdc,cr.left,cr.top,cr.right,cr.bottom);
        SelectObject(hdc,op); SelectObject(hdc,ob); DeleteObject(pen);
    }

    // Card background
    COLORREF bg = watched ? RGB(22,30,22)   // subtle green tint when watched
                : (hover  ? RGB(24,24,40)   // subtle blue tint on hover
                :            RGB(22,22,37)); // default
    HBRUSH bgbr=CreateSolidBrush(bg); FillRect(hdc,&cr,bgbr); DeleteObject(bgbr);

    // Inner 1px border
    int bw=1;
    COLORREF bc = watched ? RGB(39,210,100)
                : (hover  ? RGB(90,110,200)
                :            RGB(42,42,64));
    HPEN pen=CreatePen(PS_SOLID,1,bc);
    HPEN op=(HPEN)SelectObject(hdc,pen);
    HBRUSH ob=(HBRUSH)SelectObject(hdc,GetStockObject(NULL_BRUSH));
    Rectangle(hdc,cr.left,cr.top,cr.right,cr.bottom);
    SelectObject(hdc,op); SelectObject(hdc,ob); DeleteObject(pen);

    // Poster area
    RECT pr={cr.left+bw,cr.top+bw,cr.right-bw,cr.top+POSTER_H};
    HBITMAP bmp=nullptr;
    {std::lock_guard<std::mutex> lk(m_posterMtx); bmp=m_posters[movieIdx].bmp;}

    if(bmp){
        HDC mc=CreateCompatibleDC(hdc);
        HBITMAP ob2=(HBITMAP)SelectObject(mc,bmp);
        BITMAP bi{}; GetObjectW(bmp,sizeof(bi),&bi);
        SetStretchBltMode(hdc,HALFTONE); SetBrushOrgEx(hdc,0,0,nullptr);
        StretchBlt(hdc,pr.left,pr.top,pr.right-pr.left,pr.bottom-pr.top,
                   mc,0,0,bi.bmWidth,bi.bmHeight,SRCCOPY);
        SelectObject(mc,ob2); DeleteDC(mc);
    } else {
        HBRUSH pb=CreateSolidBrush(RGB(20,20,46)); FillRect(hdc,&pr,pb); DeleteObject(pb);
        SetBkMode(hdc,TRANSPARENT); SetTextColor(hdc,RGB(40,40,70));
        HFONT bf=CreateFontW(56,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        HFONT of=(HFONT)SelectObject(hdc,bf);
        wchar_t ini[2]={m.wtitle.empty()?L'?':m.wtitle[0],0};
        DrawTextW(hdc,ini,1,&pr,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        SelectObject(hdc,of); DeleteObject(bf);
    }

    // Card body
    SetBkMode(hdc,TRANSPARENT);
    HFONT old=(HFONT)SelectObject(hdc,m_fontSmall);

    // Title (2 lines max) — warm bright white/yellow
    // Measure actual height first, then draw, so year/revenue sits flush below
    RECT tr2={cr.left+6,cr.top+POSTER_H+6,cr.right-6,cr.top+POSTER_H+42};
    SetTextColor(hdc,RGB(255,245,180));
    int titleH = DrawTextW(hdc,m.wtitle.c_str(),-1,&tr2,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_END_ELLIPSIS|DT_CALCRECT);
    // Draw for real (CALCRECT doesn't draw)
    tr2={cr.left+6,cr.top+POSTER_H+6,cr.right-6,cr.top+POSTER_H+42};
    DrawTextW(hdc,m.wtitle.c_str(),-1,&tr2,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_END_ELLIPSIS);
    int metaY = cr.top+POSTER_H+6+titleH+2; // 2px gap after title

    // Year (left) + Revenue (right) on same line
    RECT yrevrc={cr.left+6,metaY,cr.right-6,metaY+16};
    wchar_t yr[8]; swprintf_s(yr,L"%d",m.year);
    SetTextColor(hdc,RGB(80,220,120));
    DrawTextW(hdc,yr,-1,&yrevrc,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX);
    if(m.revenue > 0){
        long long showRev = (m.adj_revenue > 0) ? m.adj_revenue : m.revenue;
        std::wstring revStr = fmtRevenue(showRev);
        SetTextColor(hdc,RGB(255,185,0));
        DrawTextW(hdc,revStr.c_str(),-1,&yrevrc,DT_RIGHT|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
    }

    // Description — fills remaining space below meta row, clipped to whole lines only
    if(!m.wdesc.empty()){
        int descTop = metaY + 20;
        int descBot = cr.bottom - CARD_PAD;
        int availH = descBot - descTop;
        // Measure line height using a single character
        RECT lineTest = {0, 0, cr.right - cr.left - CARD_PAD*2, 1000};
        int lineH = DrawTextW(hdc, L"Wg", -1, &lineTest, DT_LEFT|DT_SINGLELINE|DT_NOPREFIX|DT_CALCRECT);
        if (lineH < 1) lineH = 16;
        // Snap descBot down to a whole-line boundary
        int fullLines = availH / lineH;
        if (fullLines < 1) fullLines = 1;
        int clippedBot = descTop + fullLines * lineH;
        RECT dr2 = {cr.left+CARD_PAD, descTop, cr.right-CARD_PAD, clippedBot};
        SetTextColor(hdc,RGB(160,160,185));
        DrawTextW(hdc, m.wdesc.c_str(), -1, &dr2, DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_WORD_ELLIPSIS);
    }

    SelectObject(hdc,old);

    // Rating icon overlay — TOP-RIGHT corner of poster
    // Shows a colored badge so you can instantly see how you rated the movie
    if(watched){
        auto rit = m_ratings.find(tmdbId);
        if(rit != m_ratings.end() && rit->second != UserRating::None){
            const wchar_t* rEmoji = L"";
            COLORREF rBg = RGB(40,20,20);
            switch(rit->second){
            case UserRating::Love:    rEmoji = L"\u2764";       rBg = RGB(180,30,30);   break;
            case UserRating::Like:    rEmoji = L"\U0001F44D";   rBg = RGB(160,130,0);   break;
            case UserRating::Meh:     rEmoji = L"\U0001F937";   rBg = RGB(60,60,140);   break;
            case UserRating::Dislike: rEmoji = L"\U0001F44E";   rBg = RGB(80,80,80);    break;
            case UserRating::Barf:    rEmoji = L"\U0001F922";   rBg = RGB(30,120,30);   break;
            default: break;
            }
            // Badge: 36x36 in TOP-RIGHT corner of poster
            RECT badge = {cr.right-42, cr.top+6, cr.right-6, cr.top+42};
            HBRUSH badgeBr = CreateSolidBrush(rBg);
            FillRect(hdc, &badge, badgeBr); DeleteObject(badgeBr);
            // Slight dark border
            HPEN badgePen = CreatePen(PS_SOLID,1,RGB(0,0,0));
            HPEN oldBP=(HPEN)SelectObject(hdc,badgePen);
            HBRUSH oldBBr=(HBRUSH)SelectObject(hdc,GetStockObject(NULL_BRUSH));
            Rectangle(hdc,badge.left,badge.top,badge.right,badge.bottom);
            SelectObject(hdc,oldBP); SelectObject(hdc,oldBBr); DeleteObject(badgePen);
            // Emoji
            HFONT ef = CreateFontW(22,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                DEFAULT_PITCH, L"Segoe UI Emoji");
            HFONT oldEF = (HFONT)SelectObject(hdc, ef);
            SetBkMode(hdc,TRANSPARENT);
            SetTextColor(hdc,RGB(255,255,255));
            DrawTextW(hdc,rEmoji,-1,&badge,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
            SelectObject(hdc,oldEF); DeleteObject(ef);
        }
    }

    // Hover note overlay — when hovered and has a personal note, draw it over the
    // description area (top-down from where the description starts), replacing the desc text
    if(hover){
        auto cit = m_comments.find(tmdbId);
        bool hasNote = (cit != m_comments.end()) && !cit->second.empty();
        if(hasNote){
            const std::wstring& note = cit->second;
            // Cover the description area with a slightly different dark bg
            int descTop = metaY + 20;
            RECT noteRect = {cr.left+bw, descTop, cr.right-bw, cr.bottom-bw};
            HBRUSH noteBr = CreateSolidBrush(RGB(14,14,34));
            FillRect(hdc, &noteRect, noteBr); DeleteObject(noteBr);
            // Thin top accent line
            HPEN notePen = CreatePen(PS_SOLID,1,RGB(80,100,200));
            HPEN oldNP=(HPEN)SelectObject(hdc,notePen);
            MoveToEx(hdc,noteRect.left,noteRect.top,nullptr); LineTo(hdc,noteRect.right,noteRect.top);
            SelectObject(hdc,oldNP); DeleteObject(notePen);
            // Note text — same area as description, top-aligned
            RECT textR = {noteRect.left+CARD_PAD, noteRect.top+4, noteRect.right-CARD_PAD, noteRect.bottom-4};
            SetBkMode(hdc,TRANSPARENT);
            SetTextColor(hdc,RGB(200,210,255));
            HFONT noteF=(HFONT)SelectObject(hdc,m_fontSmall);
            DrawTextW(hdc,note.c_str(),-1,&textR,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_WORD_ELLIPSIS);
            SelectObject(hdc,noteF);
        }
    }

    // Skip overlay (drawn on top of everything)
    if(skip){
        RECT topBar={cr.left,cr.top,cr.right,cr.top+18};
        HBRUSH rb=CreateSolidBrush(RGB(192,57,43)); FillRect(hdc,&topBar,rb); DeleteObject(rb);
        SetBkMode(hdc,TRANSPARENT);
        SetTextColor(hdc,RGB(255,255,255));
        HFONT oldF=(HFONT)SelectObject(hdc,m_fontSmall);
        DrawTextW(hdc,L"NOT INTERESTED",-1,&topBar,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
        SelectObject(hdc,oldF);
    }
}
