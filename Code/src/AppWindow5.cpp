#include "AppWindow.h"
#include <windowsx.h>
#include <commctrl.h>

// ── ShowWatchedDialog ─────────────────────────────────────────────────────────
// Pops up when user clicks a card. Marks it watched, lets them pick a rating
// and write a quick comment. Rating icon is then shown as an overlay on the card.
void AppWindow::ShowWatchedDialog(int movieIdx) {
    if (movieIdx < 0 || (size_t)movieIdx >= m_movies.size()) return;
    int tid = m_movies[movieIdx].tmdb_id;

    // Toggle: if already watched, unmark and return immediately
    bool wasWatched = m_watched.count(tid) > 0;
    if (wasWatched) {
        m_watched.erase(tid);
        SaveUserData();
        UpdateStats();
        if (m_hGrid) InvalidateRect(m_hGrid, nullptr, FALSE);
        return;
    }

    // Not yet watched — mark it and open the rating/comment dialog
    m_watched.insert(tid);
    m_skipping.erase(tid);

    // Get existing rating/comment — default to Meh (undecided) if no prior rating
    UserRating curRating = UserRating::Meh;
    {
        auto it = m_ratings.find(tid);
        if (it != m_ratings.end()) curRating = it->second;
    }
    std::wstring curComment;
    {
        auto it = m_comments.find(tid);
        if (it != m_comments.end()) curComment = it->second;
    }

    // ── Dialog data ───────────────────────────────────────────────────────
    struct DlgData {
        HWND hEdit;
        UserRating rating;
        bool accepted;
        bool done;
        HWND hBtns[5]; // Love Like Meh Dislike Barf
        std::wstring comment; // captured before window is destroyed
    };
    DlgData dlgData{nullptr, curRating, false, false, {nullptr,nullptr,nullptr,nullptr,nullptr}, curComment};

    // ── Register class ────────────────────────────────────────────────────
    static bool classReg = false;
    if (!classReg) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) -> LRESULT {
            DlgData* d = (DlgData*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
            if (msg == WM_CREATE) {
                auto* cs = (CREATESTRUCTW*)lp;
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
                return 0;
            }
            if (!d) return DefWindowProcW(hwnd, msg, wp, lp);
            if (msg == WM_COMMAND) {
                int id = LOWORD(wp);
                if (id == 10) {
                    // Save — grab comment text before destroying
                    if (d->hEdit && IsWindow(d->hEdit)) {
                        int len = GetWindowTextLengthW(d->hEdit);
                        d->comment.resize(len);
                        if (len > 0) GetWindowTextW(d->hEdit, d->comment.data(), len+1);
                    }
                    d->accepted = true; d->done = true; DestroyWindow(hwnd); return 0;
                }
                if (id == 11) { d->accepted = false; d->done = true; DestroyWindow(hwnd); return 0; }
                // Rating buttons 20-24: Love Like Meh Dislike Barf
                if (id >= 20 && id <= 24) {
                    // Button index → UserRating: 0=Love(1) 1=Like(2) 2=Meh(5) 3=Dislike(3) 4=Barf(4)
                    static const UserRating kBtnRating[5] = {
                        UserRating::Love, UserRating::Like, UserRating::Meh,
                        UserRating::Dislike, UserRating::Barf
                    };
                    int btnIdx = id - 20;
                    UserRating nr = kBtnRating[btnIdx];
                    if (d->rating == nr) d->rating = UserRating::None;
                    else d->rating = nr;
                    // Update button visuals
                    for (int i = 0; i < 5; i++) {
                        bool active = (d->rating == kBtnRating[i]);
                        HWND b = d->hBtns[i];
                        if (b) { SetWindowLongPtrW(b, GWLP_USERDATA, active ? 1 : 0); InvalidateRect(b, nullptr, TRUE); }
                    }
                    return 0;
                }
            }
            if (msg == WM_KEYDOWN && wp == VK_ESCAPE) { d->accepted = true; d->done = true; DestroyWindow(hwnd); return 0; }
            if (msg == WM_CLOSE)   { d->accepted = true; d->done = true; DestroyWindow(hwnd); return 0; }
            if (msg == WM_DESTROY) { if (!d->done) { d->accepted = true; } d->done = true; return 0; }
            if (msg == WM_DRAWITEM) {
                DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lp;
                if (dis->CtlType != ODT_BUTTON) return DefWindowProcW(hwnd, msg, wp, lp);
                bool active = (GetWindowLongPtrW(dis->hwndItem, GWLP_USERDATA) == 1);
                HDC hdc = dis->hDC; RECT rc = dis->rcItem;
                COLORREF bg = active ? RGB(255,107,53) : RGB(30,30,52);
                COLORREF brd = active ? RGB(255,150,80) : RGB(70,75,110);
                HBRUSH bgBr = CreateSolidBrush(bg); FillRect(hdc, &rc, bgBr); DeleteObject(bgBr);
                HPEN pen = CreatePen(PS_SOLID,1,brd); HPEN op=(HPEN)SelectObject(hdc,pen);
                HBRUSH ob=(HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
                RoundRect(hdc,rc.left,rc.top,rc.right,rc.bottom,8,8);
                SelectObject(hdc,op); SelectObject(hdc,ob); DeleteObject(pen);
                wchar_t txt[8]={}; GetWindowTextW(dis->hwndItem,txt,8);
                SetBkMode(hdc,TRANSPARENT);
                SetTextColor(hdc, active ? RGB(255,255,255) : RGB(200,205,240));
                HFONT f = CreateFontW(22,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                    DEFAULT_PITCH, L"Segoe UI Emoji");
                HFONT of = (HFONT)SelectObject(hdc, f);
                DrawTextW(hdc,txt,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
                SelectObject(hdc,of); DeleteObject(f);
                return TRUE;
            }
            if (msg == WM_CTLCOLOREDIT) {
                HDC hdc=(HDC)wp;
                SetTextColor(hdc,RGB(210,215,245));
                SetBkColor(hdc,RGB(28,28,50));
                static HBRUSH eb = CreateSolidBrush(RGB(28,28,50));
                return (LRESULT)eb;
            }
            if (msg == WM_ERASEBKGND) {
                HDC hdc=(HDC)wp; RECT rc2; GetClientRect(hwnd,&rc2);
                HBRUSH b=CreateSolidBrush(RGB(22,22,40)); FillRect(hdc,&rc2,b); DeleteObject(b);
                return 1;
            }
            if (msg == WM_PAINT) {
                PAINTSTRUCT ps; HDC hdc=BeginPaint(hwnd,&ps);
                RECT rc2; GetClientRect(hwnd,&rc2);
                HBRUSH b=CreateSolidBrush(RGB(22,22,40)); FillRect(hdc,&rc2,b); DeleteObject(b);
                // Label above rating buttons
                SetBkMode(hdc,TRANSPARENT);
                SetTextColor(hdc,RGB(160,165,210));
                HFONT lf=CreateFontW(13,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
                HFONT of=(HFONT)SelectObject(hdc,lf);
                RECT lr{12,10,rc2.right-12,28};
                DrawTextW(hdc,L"Rate this movie:",-1,&lr,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX);
                RECT lr2{12,84,rc2.right-12,102};
                DrawTextW(hdc,L"Notes (optional):",-1,&lr2,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX);
                SelectObject(hdc,of); DeleteObject(lf);
                EndPaint(hwnd,&ps); return 0;
            }
            return DefWindowProcW(hwnd, msg, wp, lp);
        };
        wc.hInstance = m_hInst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = CreateSolidBrush(RGB(22,22,40));
        wc.lpszClassName = L"MovieWatchedDlg";
        wc.style = CS_HREDRAW|CS_VREDRAW;
        RegisterClassExW(&wc);
        classReg = true;
    }

    // ── Create window ─────────────────────────────────────────────────────
    HWND hDlg = CreateWindowExW(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        L"MovieWatchedDlg",
        L"Watched",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 420, 340,
        m_hWnd, nullptr, m_hInst, &dlgData);
    if (!hDlg) { SaveUserData(); if (m_hGrid) InvalidateRect(m_hGrid,nullptr,FALSE); return; }

    // Title
    std::wstring dlgTitle = m_movies[movieIdx].wtitle + L" — Watched!";
    SetWindowTextW(hDlg, dlgTitle.c_str());

    HFONT dlgFont = CreateFontW(14,0,0,0,FW_NORMAL,0,0,0,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");

    // Rating buttons row: ❤ 👍 🤷 👎 🤮 (display order; owner-draw for highlight)
    // kBtnRating maps button index → UserRating value (matches WM_COMMAND handler)
    static const UserRating kBtnRating[5] = {
        UserRating::Love, UserRating::Like, UserRating::Meh,
        UserRating::Dislike, UserRating::Barf
    };
    const wchar_t* emojis[] = {
        L"\u2764",             // ❤  Love
        L"\U0001F44D",         // 👍 Like
        L"\U0001F937",         // 🤷 Meh/Undecided
        L"\U0001F44E",         // 👎 Dislike
        L"\U0001F922"          // 🤮 Barf
    };
    // 5 buttons: each 68px wide, 6px gap, starting at x=12
    for (int i = 0; i < 5; i++) {
        HWND hb = CreateWindowExW(0, L"BUTTON", emojis[i],
            WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
            12 + i*74, 32, 66, 42,
            hDlg, (HMENU)(UINT_PTR)(20+i), m_hInst, nullptr);
        bool active = (curRating == kBtnRating[i]);
        SetWindowLongPtrW(hb, GWLP_USERDATA, active ? 1 : 0);
        dlgData.hBtns[i] = hb;
    }

    // Comment edit
    HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
        curComment.c_str(),
        WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|ES_WANTRETURN,
        12, 104, 390, 100, hDlg, (HMENU)300, m_hInst, nullptr);
    SendMessageW(hEdit, WM_SETFONT, (WPARAM)dlgFont, TRUE);
    dlgData.hEdit = hEdit;

    // OK / Cancel buttons — centered in 420px-wide dialog
    HWND hOK = CreateWindowExW(0, L"BUTTON", L"Save",
        WS_CHILD|WS_VISIBLE|BS_DEFPUSHBUTTON,
        120, 254, 80, 28, hDlg, (HMENU)10, m_hInst, nullptr);
    SendMessageW(hOK, WM_SETFONT, (WPARAM)dlgFont, TRUE);
    HWND hCancel = CreateWindowExW(0, L"BUTTON", L"Cancel",
        WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,
        216, 254, 80, 28, hDlg, (HMENU)11, m_hInst, nullptr);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)dlgFont, TRUE);

    // Center over main window
    RECT mwr; GetWindowRect(m_hWnd, &mwr);
    RECT dlgr; GetWindowRect(hDlg, &dlgr);
    int dw = dlgr.right-dlgr.left, dh = dlgr.bottom-dlgr.top;
    SetWindowPos(hDlg, HWND_TOP,
        mwr.left+(mwr.right-mwr.left-dw)/2,
        mwr.top +(mwr.bottom-mwr.top -dh)/2,
        0,0,SWP_NOSIZE);

    ShowWindow(hDlg, SW_SHOW);
    SetFocus(hEdit);

    // Modal loop
    MSG msg2{};
    while (!dlgData.done && GetMessageW(&msg2, nullptr, 0, 0)) {
        if (IsWindow(hDlg) && !IsDialogMessageW(hDlg, &msg2)) {
            TranslateMessage(&msg2);
            DispatchMessageW(&msg2);
        }
    }

    // Comment was captured in DlgData by the Save handler before DestroyWindow
    UserRating finalRating = dlgData.rating;
    std::wstring finalComment = dlgData.comment;
    bool accepted = dlgData.accepted;

    if (IsWindow(hDlg)) DestroyWindow(hDlg);
    DeleteObject(dlgFont);

    if (accepted) {
        // Apply rating
        if (finalRating == UserRating::None) m_ratings.erase(tid);
        else m_ratings[tid] = finalRating;
        // Apply comment
        if (finalComment.empty()) m_comments.erase(tid);
        else m_comments[tid] = finalComment;
    } else {
        // Cancelled — if they weren't already watched, remove the watch
        if (!wasWatched) m_watched.erase(tid);
    }

    SaveUserData();
    UpdateStats();
    if (m_hGrid) InvalidateRect(m_hGrid, nullptr, FALSE);
}
