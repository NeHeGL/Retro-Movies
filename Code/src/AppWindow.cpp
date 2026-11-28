#include "AppWindow.h"
#include "resource.h"
#include <windowsx.h>
#include <algorithm>
#include <shlobj.h>
#include <objbase.h>
#include <gdiplus.h>
#pragma comment(lib,"gdiplus.lib")

AppWindow::AppWindow() {}
AppWindow::~AppWindow() {
    SaveUserData();
    if (m_fontUI)    DeleteObject(m_fontUI);
    if (m_fontBold)  DeleteObject(m_fontBold);
    if (m_fontSmall) DeleteObject(m_fontSmall);
    if (m_fontTitle) DeleteObject(m_fontTitle);
    if (m_fontCard)  DeleteObject(m_fontCard);
    if (m_fontEmoji) DeleteObject(m_fontEmoji);
    if (m_brBg)      DeleteObject(m_brBg);
    if (m_brCard)    DeleteObject(m_brCard);
    if (m_brToolbar) DeleteObject(m_brToolbar);
    std::lock_guard<std::mutex> lk(m_posterMtx);
    for (auto& e : m_posters) if (e.bmp) DeleteObject(e.bmp);
}

LRESULT CALLBACK AppWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    AppWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = reinterpret_cast<AppWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hWnd = hwnd;
    } else {
        self = reinterpret_cast<AppWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) return self->HandleMsg(hwnd, msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK AppWindow::GridProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    AppWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = reinterpret_cast<AppWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<AppWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) return self->HandleGrid(hwnd, msg, wp, lp);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool AppWindow::Create(HINSTANCE hInst, int nCmdShow) {
    m_hInst = hInst;
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc); wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=WndProc; wc.hInstance=hInst;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=(HICON)LoadImageW(hInst,MAKEINTRESOURCEW(IDI_APP),IMAGE_ICON,
        GetSystemMetrics(SM_CXICON),GetSystemMetrics(SM_CYICON),0);
    wc.hIconSm=(HICON)LoadImageW(hInst,MAKEINTRESOURCEW(IDI_APP),IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),0);
    wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName=L"RetroMoviesMain";
    RegisterClassExW(&wc);
    WNDCLASSEXW gc{};
    gc.cbSize=sizeof(gc); gc.style=CS_HREDRAW|CS_VREDRAW;
    gc.lpfnWndProc=GridProc; gc.hInstance=hInst;
    gc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    gc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    gc.lpszClassName=L"RetroMoviesGrid";
    RegisterClassExW(&gc);
    m_hWnd = CreateWindowExW(0, L"RetroMoviesMain", L"RetroMovies",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,CW_USEDEFAULT,1440,900,
        nullptr,nullptr,hInst,this);
    if (!m_hWnd) return false;
    ShowWindow(m_hWnd,nCmdShow); UpdateWindow(m_hWnd);
    return true;
}

void AppWindow::Run() {
    MSG msg{};
    while (GetMessageW(&msg,nullptr,0,0)) {
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
}

HWND AppWindow::MakeButton(HWND parent, const wchar_t* text, int id, int x, int y, int w, int h, bool bold) {
    HWND b = CreateWindowExW(0, L"BUTTON", text,
        WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
        x, y, w, h, parent, (HMENU)(UINT_PTR)id, m_hInst, nullptr);
    SendMessageW(b, WM_SETFONT, (WPARAM)(bold?m_fontBold:m_fontSmall), TRUE);
    return b;
}

void AppWindow::CreateControls() {
    // Fonts
    m_fontUI    = CreateFontW(15,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    m_fontBold  = CreateFontW(15,0,0,0,FW_BOLD,  0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    m_fontSmall = CreateFontW(12,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    m_fontTitle = CreateFontW(22,0,0,0,FW_BOLD,  0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    m_fontCard  = CreateFontW(13,0,0,0,FW_BOLD,  0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    m_fontEmoji = CreateFontW(20,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI Emoji");
    // Brushes
    m_brBg      = CreateSolidBrush(RGB(12,12,22));
    m_brCard    = CreateSolidBrush(RGB(22,22,36));
    m_brToolbar = CreateSolidBrush(RGB(16,17,30));

    // Search edit — subclassed for dark-bg placeholder
    m_hSearch = CreateWindowExW(0, L"EDIT", L"",
        WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,
        0,0,400,32, m_hWnd,(HMENU)IDC_SEARCH_EDIT,m_hInst,nullptr);
    SendMessageW(m_hSearch, WM_SETFONT, (WPARAM)m_fontUI, TRUE);
    SetWindowSubclass(m_hSearch, SearchEditProc, 1, (DWORD_PTR)this);

    // View/sort toolbar buttons
    const wchar_t* viewTxt[] = {L"By Genre", L"A \u2013 Z", L"Newest First", L"Oldest First", L"Box Office"};
    int viewIDs[] = {IDC_VIEW_GENRE, IDC_VIEW_AZ, IDC_VIEW_YEAR_NEW, IDC_VIEW_YEAR_OLD, IDC_VIEW_REVENUE};
    for(int i = 0; i < 5; ++i)
        m_viewButtons.push_back(MakeButton(m_hWnd, viewTxt[i], viewIDs[i], 0, 0, 110, BTN_H));

    // Grid panel — takes remaining space
    m_hGrid = CreateWindowExW(0, L"RetroMoviesGrid", L"",
        WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_TABSTOP,
        0, 0, 100, 100, m_hWnd, (HMENU)IDC_GRID_PANEL, m_hInst, this);

    LoadData();
}

void AppWindow::LoadData() {
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dir = exePath;
    auto pos = dir.rfind(L'\\');
    if (pos != std::wstring::npos) dir = dir.substr(0, pos+1);
    else dir += L'\\';
    LoadMovies(dir+L"tmdb_movies.json", dir+L"boxoffice.json", m_movies);
    m_posters.resize(m_movies.size());

    LoadUserData();

    ApplyFilter();
    HighlightViewButton(m_viewMode);

    RECT cr2; GetClientRect(m_hWnd,&cr2);
    DoLayout(cr2.right, cr2.bottom);
    UpdateStats();
}

void AppWindow::ApplyFilter() {
    m_filtered.clear();
    for (int i=0;i<(int)m_movies.size();++i) {
        const Movie& m = m_movies[i];
        // No era filter — show all years (removed Gen-X/Millennial/Gen-Z buttons)
        if (!m_searchText.empty()) {
            // Build lowercase search term
            std::wstring ls=m_searchText; for(auto& c:ls) c=(wchar_t)towlower(c);
            // Search title
            std::wstring lo=m.wtitle; for(auto& c:lo) c=(wchar_t)towlower(c);
            if(lo.find(ls)!=std::wstring::npos) goto search_ok;
            // Search director
            if(!m.director.empty()){
                std::wstring ld=s2w(m.director); for(auto& c:ld) c=(wchar_t)towlower(c);
                if(ld.find(ls)!=std::wstring::npos) goto search_ok;
            }
            // Search cast
            if(!m.cast_str.empty()){
                std::wstring lc=s2w(m.cast_str); for(auto& c:lc) c=(wchar_t)towlower(c);
                if(lc.find(ls)!=std::wstring::npos) goto search_ok;
            }
            // Search genres
            for(auto& g:m.genres){
                std::wstring lg=s2w(g); for(auto& c:lg) c=(wchar_t)towlower(c);
                if(lg.find(ls)!=std::wstring::npos) goto search_ok;
            }
            // Search keywords (franchise/character names)
            if(!m.keywords.empty()){
                std::wstring lk=s2w(m.keywords); for(auto& c:lk) c=(wchar_t)towlower(c);
                if(lk.find(ls)!=std::wstring::npos) goto search_ok;
            }
            // Search series name
            if(!m.series.empty()){
                std::wstring lseries=s2w(m.series); for(auto& c:lseries) c=(wchar_t)towlower(c);
                if(lseries.find(ls)!=std::wstring::npos) goto search_ok;
            }
            continue; // no match
            search_ok:;
        }
        m_filtered.push_back(i);
    }
    auto& mv=m_movies; auto& fv=m_filtered;
    switch(m_viewMode) {
    case ViewMode::ByAZ:
        std::stable_sort(fv.begin(),fv.end(),[&](int a,int b){return mv[a].title<mv[b].title;}); break;
    case ViewMode::ByYearNew:
        std::stable_sort(fv.begin(),fv.end(),[&](int a,int b){return mv[a].year>mv[b].year;}); break;
    case ViewMode::ByYearOld:
        std::stable_sort(fv.begin(),fv.end(),[&](int a,int b){return mv[a].year<mv[b].year;}); break;
    case ViewMode::ByRevenue:
        std::stable_sort(fv.begin(),fv.end(),[&](int a,int b){return mv[a].adj_revenue>mv[b].adj_revenue;}); break;
    default:
        std::stable_sort(fv.begin(),fv.end(),[&](int a,int b){
            if(mv[a].primaryGenre()!=mv[b].primaryGenre()) return mv[a].primaryGenre()<mv[b].primaryGenre();
            // Within genre: sort by year ascending (chronological order)
            if(mv[a].year!=mv[b].year) return mv[a].year<mv[b].year;
            return mv[a].rating>mv[b].rating;
        }); break;
    }
    BuildSections();
}

void AppWindow::BuildSections() {
    m_sections.clear();

    auto addSec = [&](std::wstring name, std::vector<int> idxs) {
        if (idxs.empty()) return;
        GenreSection sec; sec.name = std::move(name); sec.indices = std::move(idxs);
        m_sections.push_back(std::move(sec));
    };

    switch (m_viewMode) {

    case ViewMode::ByGenre: {
        // One section per primary genre, movies sorted by rating within
        std::map<std::string, std::vector<int>> groups;
        std::vector<std::string> order;
        for (int i=0;i<(int)m_filtered.size();++i) {
            const std::string& pg = m_movies[m_filtered[i]].primaryGenre();
            if (groups.find(pg)==groups.end()) order.push_back(pg);
            groups[pg].push_back(i);
        }
        for (auto& g : order) addSec(s2w(g), groups[g]);
        break;
    }

    case ViewMode::ByAZ: {
        // One section per first letter
        std::map<wchar_t, std::vector<int>> groups;
        std::vector<wchar_t> order;
        for (int i=0;i<(int)m_filtered.size();++i) {
            const std::wstring& t = m_movies[m_filtered[i]].wtitle;
            wchar_t ch = t.empty() ? L'#' : (wchar_t)towupper(t[0]);
            if (ch < L'A' || ch > L'Z') ch = L'#';
            if (groups.find(ch)==groups.end()) order.push_back(ch);
            groups[ch].push_back(i);
        }
        std::sort(order.begin(), order.end());
        for (wchar_t ch : order) { wchar_t s[2]={ch,0}; addSec(s, groups[ch]); }
        break;
    }

    case ViewMode::ByYearNew:
    case ViewMode::ByYearOld: {
        // One section per year
        std::map<int, std::vector<int>> groups;
        std::vector<int> order;
        for (int i=0;i<(int)m_filtered.size();++i) {
            int yr = m_movies[m_filtered[i]].year;
            if (groups.find(yr)==groups.end()) order.push_back(yr);
            groups[yr].push_back(i);
        }
        if (m_viewMode==ViewMode::ByYearNew)
            std::sort(order.begin(),order.end(),[](int a,int b){return a>b;});
        else
            std::sort(order.begin(),order.end());
        for (int yr : order) { wchar_t s[8]; swprintf_s(s,L"%d",yr); addSec(s, groups[yr]); }
        break;
    }

    case ViewMode::ByRevenue: {
        // Milestone buckets by adjusted revenue
        struct { const wchar_t* label; long long lo; long long hi; } buckets[] = {
            {L"$1 Billion+",       1000000000LL, LLONG_MAX},
            {L"$500 Million+",      500000000LL, 1000000000LL},
            {L"$200 Million+",      200000000LL,  500000000LL},
            {L"$100 Million+",      100000000LL,  200000000LL},
            {L"$50 Million+",        50000000LL,  100000000LL},
            {L"Under $50 Million",          0LL,   50000000LL},
        };
        for (auto& b : buckets) {
            std::vector<int> idxs;
            for (int i=0;i<(int)m_filtered.size();++i) {
                long long rev = m_movies[m_filtered[i]].adj_revenue;
                if (rev > 0 && rev >= b.lo && rev < b.hi) idxs.push_back(i);
            }
            addSec(b.label, idxs);
        }
        // Movies with no revenue data
        {
            std::vector<int> idxs;
            for (int i=0;i<(int)m_filtered.size();++i)
                if (m_movies[m_filtered[i]].adj_revenue <= 0) idxs.push_back(i);
            addSec(L"No Box Office Data", idxs);
        }
        break;
    }

    } // switch
}

void AppWindow::RefreshGrid() {
    m_scrollPos=0; m_hoverCard=-1; m_selectedIdx=-1;
    HideCardButtons();
    if (m_hGrid) {
        RECT cr; GetClientRect(m_hGrid,&cr);
        int totalH=GridTotalHeight(cr.right-cr.left), viewH=cr.bottom-cr.top;
        SCROLLINFO si{}; si.cbSize=sizeof(si); si.fMask=SIF_RANGE|SIF_PAGE|SIF_POS;
        si.nMin=0; si.nMax=totalH; si.nPage=viewH; si.nPos=0;
        SetScrollInfo(m_hGrid,SB_VERT,&si,TRUE);
        InvalidateRect(m_hGrid,nullptr,TRUE);
    }
    InvalidateRect(m_hWnd,nullptr,FALSE);
}

void AppWindow::UpdateStats() {
    // Invalidate the header/toolbar area to update stats shown there
    RECT cr; GetClientRect(m_hWnd,&cr);
    RECT hr{0,0,cr.right,HEADER_H+TOOLBAR_H+SEARCH_H};
    InvalidateRect(m_hWnd,&hr,FALSE);
}

void AppWindow::SetViewMode(ViewMode vm) {
    m_viewMode=vm; ApplyFilter(); HighlightViewButton(vm); RefreshGrid();
}

void AppWindow::OnSearchChange() {
    int len=GetWindowTextLengthW(m_hSearch);
    m_searchText.resize(len);
    if(len>0) GetWindowTextW(m_hSearch,m_searchText.data(),len+1);
    ApplyFilter(); RefreshGrid(); UpdateStats();
}

void AppWindow::ToggleWatched(int movieIdx) {
    if(movieIdx<0||(size_t)movieIdx>=m_movies.size()) return;
    int tid=m_movies[movieIdx].tmdb_id;
    if(m_watched.count(tid)) m_watched.erase(tid);
    else { m_watched.insert(tid); m_skipping.erase(tid); }
    HighlightCardButtons(movieIdx);
    if(m_hGrid) InvalidateRect(m_hGrid,nullptr,FALSE);
    SaveUserData();
}

void AppWindow::SetRating(int movieIdx, UserRating r) {
    if(movieIdx<0||(size_t)movieIdx>=m_movies.size()) return;
    int tid=m_movies[movieIdx].tmdb_id;
    auto it=m_ratings.find(tid);
    if(it!=m_ratings.end()&&it->second==r) m_ratings.erase(it);
    else m_ratings[tid]=r;
    HighlightCardButtons(movieIdx);
    if(m_hGrid) InvalidateRect(m_hGrid,nullptr,FALSE);
    SaveUserData();
}

int AppWindow::GridCols(int gridWidth) const {
    int cols=(gridWidth-2*CARD_MARGIN+CARD_GAP)/(CARD_W+CARD_GAP);
    return cols<1?1:cols;
}

int AppWindow::GridTotalHeight(int gridWidth) const {
    int cols=GridCols(gridWidth); int total=CARD_MARGIN;
    for(auto& sec:m_sections) {
        total+=SECTION_H;
        int rows=((int)sec.indices.size()+cols-1)/cols;
        total+=rows*(CARD_H+CARD_GAP)+CARD_GAP;
    }
    return total;
}
bool AppWindow::CardRectAt(int si, int ci, int gridWidth, int scrollPos, RECT& out) const {
    if(si<0||si>=(int)m_sections.size()) return false;
    int cols=GridCols(gridWidth);
    int cw=CARD_W; // fixed card width — spacing between cards adjusts to fill row
    // Distribute leftover space as extra gap between columns
    int totalCardsW=cols*cw;
    int extraSpace=gridWidth-2*CARD_MARGIN-totalCardsW;
    int gap=(cols>1)?(extraSpace/(cols-1)):0;
    if(gap<CARD_GAP) gap=CARD_GAP; // never less than minimum gap
    int row=ci/cols, col=ci%cols;
    int x=CARD_MARGIN+col*(cw+gap);
    int y=m_sections[si].yOffset+SECTION_H+row*(CARD_H+CARD_GAP)-scrollPos;
    out={x,y,x+cw,y+CARD_H};
    return true;
}
int AppWindow::HitTestCard(int mx, int my, int gridWidth, int scrollPos, int& outMovieIdx) const {
    for(int si=0;si<(int)m_sections.size();++si) {
        for(int ci=0;ci<(int)m_sections[si].indices.size();++ci) {
            RECT r; if(!CardRectAt(si,ci,gridWidth,scrollPos,r)) continue;
            if(mx>=r.left&&mx<r.right&&my>=r.top&&my<r.bottom) {
                outMovieIdx=m_filtered[m_sections[si].indices[ci]];
                return si*10000+ci;
            }
        }
    }
    outMovieIdx=-1; return -1;
}

std::wstring AppWindow::PosterCachePath(int movieIdx) {
    // Store posters in a "posters" subfolder next to the exe — easy to bundle for distribution
    wchar_t exePath[MAX_PATH]; GetModuleFileNameW(nullptr,exePath,MAX_PATH);
    std::wstring path=exePath;
    auto sl=path.rfind(L'\\');
    if(sl!=std::wstring::npos) path=path.substr(0,sl+1);
    path+=L"posters\\";
    CreateDirectoryW(path.c_str(),nullptr);
    const Movie& m=m_movies[movieIdx];
    // poster is a full URL like https://image.tmdb.org/t/p/w342/abc123.jpg
    // Extract just the filename part after the last '/'
    std::wstring fullUrl = s2w(m.poster);
    size_t lastSlash = fullUrl.rfind(L'/');
    std::wstring fn = (lastSlash != std::wstring::npos) ? fullUrl.substr(lastSlash+1) : fullUrl;
    // Remove any query string
    size_t q = fn.find(L'?');
    if (q != std::wstring::npos) fn = fn.substr(0, q);
    if (fn.empty()) fn = std::to_wstring(m.tmdb_id) + L".jpg";
    return path+fn;
}

// Load a JPEG/PNG from disk via GDI+ and store at native image size.
// PaintCard will StretchBlt to fill whatever card width is currently in use.
HBITMAP AppWindow::LoadPosterFromFile(const std::wstring& path) {
    Gdiplus::Bitmap* img = Gdiplus::Bitmap::FromFile(path.c_str());
    if (!img || img->GetLastStatus() != Gdiplus::Ok) { delete img; return nullptr; }

    int srcW = (int)img->GetWidth();
    int srcH = (int)img->GetHeight();
    if (srcW <= 0 || srcH <= 0) { delete img; return nullptr; }

    // Keep native resolution — StretchBlt in PaintCard handles scaling
    BITMAPINFOHEADER bi{};
    bi.biSize=sizeof(bi); bi.biWidth=srcW; bi.biHeight=-srcH;
    bi.biPlanes=1; bi.biBitCount=32; bi.biCompression=BI_RGB;
    void* bits=nullptr;
    HDC screenDC=GetDC(nullptr);
    HBITMAP hbm=CreateDIBSection(screenDC,(BITMAPINFO*)&bi,DIB_RGB_COLORS,&bits,nullptr,0);
    if(!hbm){ ReleaseDC(nullptr,screenDC); delete img; return nullptr; }
    HDC memDC=CreateCompatibleDC(screenDC);
    HBITMAP oldBm=(HBITMAP)SelectObject(memDC,hbm);
    Gdiplus::Graphics g(memDC);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.DrawImage(img,0,0,srcW,srcH);
    SelectObject(memDC,oldBm);
    DeleteDC(memDC);
    ReleaseDC(nullptr,screenDC);
    delete img;
    return hbm;
}

// Helper: download a URL into a buffer using WinINet.
// Returns true and fills 'out' if >= minSize bytes received.
static bool WinInetDownload(const std::wstring& url, std::vector<BYTE>& out, DWORD minSize=4096) {
    out.clear();
    HINTERNET hI=InternetOpenW(L"RetroMovies/1.0",INTERNET_OPEN_TYPE_PRECONFIG,nullptr,nullptr,0);
    if(!hI) return false;
    HINTERNET hU=InternetOpenUrlW(hI,url.c_str(),nullptr,0,INTERNET_FLAG_RELOAD,0);
    if(hU){
        BYTE buf[8192]; DWORD nr=0;
        while(InternetReadFile(hU,buf,sizeof(buf),&nr)&&nr>0)
            out.insert(out.end(),buf,buf+nr);
        InternetCloseHandle(hU);
    }
    InternetCloseHandle(hI);
    return out.size()>=minSize;
}

// Helper: ask OMDB (free tier, no key needed for poster lookup) for a poster URL
// given a title+year. Returns empty string if not found.
static std::wstring OmdbPosterUrl(const std::string& title, int year) {
    // URL-encode title
    std::wstring wt; int n=MultiByteToWideChar(CP_UTF8,0,title.c_str(),-1,nullptr,0);
    if(n>1){ wt.resize(n-1); MultiByteToWideChar(CP_UTF8,0,title.c_str(),-1,wt.data(),n); }
    // Simple percent-encode (spaces -> %20, etc.)
    std::wstring enc;
    for(wchar_t c : wt){
        if(c==L' ') enc+=L"%20";
        else if(c==L'&') enc+=L"%26";
        else if(c==L'\'') enc+=L"%27";
        else if(c==L':') enc+=L"%3A";
        else enc+=c;
    }
    // Use the public OMDB endpoint with the free key "trilogy"
    std::wstring url=L"http://www.omdbapi.com/?t="+enc+L"&y="+std::to_wstring(year)+L"&apikey=trilogy";
    std::vector<BYTE> resp;
    if(!WinInetDownload(url,resp,20)) return L"";
    // Parse "Poster":"<url>" from JSON response (simple scan, no full parser needed)
    std::string s(resp.begin(),resp.end());
    auto p=s.find("\"Poster\""); if(p==std::string::npos) return L"";
    p=s.find('"',p+8); if(p==std::string::npos) return L"";
    ++p;
    auto e=s.find('"',p); if(e==std::string::npos) return L"";
    std::string posterUrl=s.substr(p,e-p);
    if(posterUrl.empty()||posterUrl=="N/A") return L"";
    // Convert to wide
    int wn=MultiByteToWideChar(CP_UTF8,0,posterUrl.c_str(),-1,nullptr,0);
    std::wstring wurl(wn-1,L'\0');
    MultiByteToWideChar(CP_UTF8,0,posterUrl.c_str(),-1,wurl.data(),wn);
    return wurl;
}

void AppWindow::RequestPoster(int movieIdx) {
    { std::lock_guard<std::mutex> lk(m_posterMtx);
      if(m_posters[movieIdx].tried||m_posters[movieIdx].loading) return;
      // Throttle concurrent downloads
      if(m_activeDownloads.load()>=MAX_DOWNLOADS) return;
      m_posters[movieIdx].loading=true;
      m_activeDownloads++; }
    std::wstring cacheJpg=PosterCachePath(movieIdx);
    std::wstring posterUrl=s2w(m_movies[movieIdx].poster);
    std::string  movieTitle=m_movies[movieIdx].title;
    int          movieYear =m_movies[movieIdx].year;
    HWND hwnd=m_hWnd;
    std::thread([this,movieIdx,cacheJpg,posterUrl,movieTitle,movieYear,hwnd](){
        HBITMAP bmp=nullptr;
        // If already cached on disk, load it (no network needed)
        if(GetFileAttributesW(cacheJpg.c_str())!=INVALID_FILE_ATTRIBUTES){
            bmp=LoadPosterFromFile(cacheJpg);
        }
        // Download from primary URL (TMDB) if not cached
        if(!bmp&&!posterUrl.empty()){
            std::vector<BYTE> data;
            if(WinInetDownload(posterUrl,data,4096)){
                HANDLE hf=CreateFileW(cacheJpg.c_str(),GENERIC_WRITE,0,nullptr,
                    CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
                if(hf!=INVALID_HANDLE_VALUE){
                    DWORD written=0;
                    WriteFile(hf,data.data(),(DWORD)data.size(),&written,nullptr);
                    CloseHandle(hf);
                    bmp=LoadPosterFromFile(cacheJpg);
                }
            }
        }
        // OMDB fallback — try fetching poster from OMDB if TMDB failed
        if(!bmp&&!movieTitle.empty()){
            std::wstring omdbUrl=OmdbPosterUrl(movieTitle,movieYear);
            if(!omdbUrl.empty()){
                std::vector<BYTE> data2;
                if(WinInetDownload(omdbUrl,data2,4096)){
                    // Save with a tmdb_id-based name to avoid collision
                    wchar_t exePath[MAX_PATH]; GetModuleFileNameW(nullptr,exePath,MAX_PATH);
                    std::wstring dir=exePath; auto sl=dir.rfind(L'\\');
                    if(sl!=std::wstring::npos) dir=dir.substr(0,sl+1);
                    // Extract filename from OMDB URL (usually ends in SX300.jpg or similar)
                    std::wstring omdbFn; auto ls2=omdbUrl.rfind(L'/');
                    if(ls2!=std::wstring::npos) omdbFn=omdbUrl.substr(ls2+1);
                    // Strip query strings
                    auto qs=omdbFn.find(L'?'); if(qs!=std::wstring::npos) omdbFn=omdbFn.substr(0,qs);
                    if(omdbFn.empty()) omdbFn=std::to_wstring(m_movies[movieIdx].tmdb_id)+L"_omdb.jpg";
                    std::wstring omdbCache=dir+L"posters\\"+omdbFn;
                    HANDLE hf=CreateFileW(omdbCache.c_str(),GENERIC_WRITE,0,nullptr,
                        CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
                    if(hf!=INVALID_HANDLE_VALUE){
                        DWORD written=0;
                        WriteFile(hf,data2.data(),(DWORD)data2.size(),&written,nullptr);
                        CloseHandle(hf);
                        bmp=LoadPosterFromFile(omdbCache);
                    }
                }
            }
        }
        m_activeDownloads--;
        { std::lock_guard<std::mutex> lk(m_posterMtx);
          m_posters[movieIdx].bmp=bmp; m_posters[movieIdx].tried=true; m_posters[movieIdx].loading=false; }
        PostMessageW(hwnd,WM_POSTER_READY,(WPARAM)movieIdx,0);
    }).detach();
}
