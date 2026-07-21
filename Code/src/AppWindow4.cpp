#include "AppWindow.h"
#include <windowsx.h>
#include <fstream>
#include <sstream>
#include <commctrl.h>
#pragma comment(lib, "comctl32.lib")

// ── Search edit subclass — draws placeholder text on dark background ──────────
LRESULT CALLBACK AppWindow::SearchEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                            UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
    if (msg == WM_PAINT && GetWindowTextLengthW(hwnd) == 0) {
        // Let the edit paint itself first (draws background color + blinking cursor)
        LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
        // Then draw placeholder on top with transparent background (cursor shows through)
        HDC hdc = GetDC(hwnd);
        RECT rc; GetClientRect(hwnd, &rc);
        HFONT hintFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, TRUE, 0, 0,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        HFONT oldFont = (HFONT)SelectObject(hdc, hintFont);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(100, 105, 155));
        RECT tr = rc; tr.left += 4;
        DrawTextW(hdc, L"Search movies, actors, directors, genres, series...",
            -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(hdc, oldFont);
        DeleteObject(hintFont);
        ReleaseDC(hwnd, hdc);
        return r;
    }

    if (msg == WM_NCDESTROY)
        RemoveWindowSubclass(hwnd, SearchEditProc, uIdSubclass);
    return DefSubclassProc(hwnd, msg, wp, lp);
}

// ── User data path ────────────────────────────────────────────────────────────
// Stores user progress in %APPDATA%\RetroMovies\userdata.json so it survives
// app updates and is not tied to any installation directory.
std::wstring AppWindow::UserDataPath() {
    wchar_t appData[MAX_PATH] = {};
    DWORD len = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
        GetTempPathW(MAX_PATH, appData);  // fallback: temp dir
    std::wstring dir = std::wstring(appData) + L"\\RetroMovies";
    CreateDirectoryW(dir.c_str(), nullptr);  // no-op if already exists
    return dir + L"\\userdata.json";
}

// ── Simple JSON helpers (write only) ──────────────────────────────────────────
static std::string escapeJson(const std::wstring& ws) {
    // Convert wide to UTF-8
    int n = WideCharToMultiByte(CP_UTF8,0,ws.c_str(),-1,nullptr,0,nullptr,nullptr);
    std::string s(n-1,'\0');
    WideCharToMultiByte(CP_UTF8,0,ws.c_str(),-1,s.data(),n,nullptr,nullptr);
    std::string out; out.reserve(s.size());
    for(unsigned char c : s){
        if(c=='"')  { out+="\\\""; }
        else if(c=='\\') { out+="\\\\"; }
        else if(c=='\n') { out+="\\n"; }
        else if(c=='\r') { out+="\\r"; }
        else if(c=='\t') { out+="\\t"; }
        else out+=(char)c;
    }
    return out;
}

// ── SaveUserData ──────────────────────────────────────────────────────────────
void AppWindow::SaveUserData() {
    std::string json = "{\n";

    // UI state — view mode
    json += "  \"viewMode\": " + std::to_string((int)m_viewMode) + ",\n";

    // watched array (tmdb_ids)
    json += "  \"watched\": [";
    bool first=true;
    for(int id : m_watched){ if(!first)json+=","; json+=std::to_string(id); first=false; }
    json += "],\n";

    // skipping array
    json += "  \"skipping\": [";
    first=true;
    for(int id : m_skipping){ if(!first)json+=","; json+=std::to_string(id); first=false; }
    json += "],\n";

    // ratings object  { "tmdb_id": rating_int, ... }
    json += "  \"ratings\": {";
    first=true;
    for(auto& kv : m_ratings){
        if(!first)json+=",";
        json+="\""+std::to_string(kv.first)+"\":"+std::to_string((int)kv.second);
        first=false;
    }
    json += "},\n";

    // comments object  { "tmdb_id": "comment text", ... }
    json += "  \"comments\": {";
    first=true;
    for(auto& kv : m_comments){
        if(kv.second.empty()) continue;
        if(!first)json+=",";
        json+="\""+std::to_string(kv.first)+"\":\""+escapeJson(kv.second)+"\"";
        first=false;
    }
    json += "}\n}\n";

    std::wstring path=UserDataPath();
    HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h!=INVALID_HANDLE_VALUE){
        DWORD written=0;
        WriteFile(h,json.c_str(),(DWORD)json.size(),&written,nullptr);
        CloseHandle(h);
    }
}

// ── LoadUserData ──────────────────────────────────────────────────────────────
// Parses userdata.json using the same mini JSON parser from MovieData.cpp.
// We duplicate just what we need here (simple key-value lookup).
void AppWindow::LoadUserData() {
    std::wstring path=UserDataPath();
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if(h==INVALID_HANDLE_VALUE) return;
    DWORD sz=GetFileSize(h,nullptr);
    std::string buf(sz,'\0'); DWORD rd=0;
    ReadFile(h,buf.data(),sz,&rd,nullptr); CloseHandle(h);

    // Build a tmdb_id lookup: title->index
    std::map<int,int> idToIdx;
    for(int i=0;i<(int)m_movies.size();++i)
        idToIdx[m_movies[i].tmdb_id]=i;

    // Simple hand-rolled parser for our known format
    // watched: [id, ...]
    auto findArr = [&](const std::string& key) -> std::vector<int> {
        std::vector<int> out;
        std::string tok="\""+key+"\"";
        auto pos=buf.find(tok); if(pos==std::string::npos) return out;
        pos=buf.find('[',pos); if(pos==std::string::npos) return out;
        size_t end=buf.find(']',pos);
        std::string arr=buf.substr(pos+1,end-pos-1);
        std::stringstream ss(arr); std::string item;
        while(std::getline(ss,item,',')){
            try{ out.push_back(std::stoi(item)); } catch(...){}
        }
        return out;
    };

    // viewMode and genFilter — simple integer values
    auto findInt = [&](const std::string& key, int defaultVal) -> int {
        std::string tok = "\"" + key + "\"";
        auto pos = buf.find(tok);
        if(pos == std::string::npos) return defaultVal;
        pos = buf.find(':', pos);
        if(pos == std::string::npos) return defaultVal;
        ++pos;
        while(pos < buf.size() && (buf[pos]==' '||buf[pos]=='\t'||buf[pos]=='\n'||buf[pos]=='\r')) ++pos;
        size_t end = pos;
        while(end < buf.size() && buf[end]!=','&&buf[end]!='\n'&&buf[end]!='}') ++end;
        try { return std::stoi(buf.substr(pos, end-pos)); } catch(...) { return defaultVal; }
    };
    m_viewMode = (ViewMode)findInt("viewMode", (int)ViewMode::ByGenre);

    for(int id : findArr("watched"))  { auto it=idToIdx.find(id); if(it!=idToIdx.end()) m_watched.insert(id); }
    for(int id : findArr("skipping")) { auto it=idToIdx.find(id); if(it!=idToIdx.end()) m_skipping.insert(id); }

    // ratings: {"id": int, ...}
    {
        std::string tok="\"ratings\"";
        auto pos=buf.find(tok);
        if(pos!=std::string::npos){
            pos=buf.find('{',pos); size_t end=buf.find('}',pos);
            std::string obj=buf.substr(pos+1,end-pos-1);
            // parse "key":val pairs
            size_t p=0;
            while(p<obj.size()){
                size_t qs=obj.find('"',p); if(qs==std::string::npos) break;
                size_t qe=obj.find('"',qs+1); if(qe==std::string::npos) break;
                std::string key=obj.substr(qs+1,qe-qs-1);
                size_t col=obj.find(':',qe); if(col==std::string::npos) break;
                size_t vs=col+1; while(vs<obj.size()&&obj[vs]==' ') vs++;
                size_t ve=vs; while(ve<obj.size()&&obj[ve]!=','&&obj[ve]!='}') ve++;
                try{
                    int id=std::stoi(key); int val=std::stoi(obj.substr(vs,ve-vs));
                    m_ratings[id]=(UserRating)val;
                } catch(...){}
                p=ve+1;
            }
        }
    }

    // comments: {"id": "text", ...}
    {
        std::string tok="\"comments\"";
        auto pos=buf.find(tok);
        if(pos!=std::string::npos){
            pos=buf.find('{',pos); size_t end=buf.rfind('}');
            std::string obj=buf.substr(pos+1,end-pos-1);
            size_t p=0;
            while(p<obj.size()){
                size_t ks=obj.find('"',p); if(ks==std::string::npos) break;
                size_t ke=obj.find('"',ks+1); if(ke==std::string::npos) break;
                std::string key=obj.substr(ks+1,ke-ks-1);
                size_t col=obj.find(':',ke); if(col==std::string::npos) break;
                size_t vs=obj.find('"',col); if(vs==std::string::npos) break;
                // scan for unescaped closing quote
                size_t ve=vs+1;
                while(ve<obj.size()){
                    if(obj[ve]=='\\') { ve+=2; continue; }
                    if(obj[ve]=='"') break;
                    ve++;
                }
                // Decode the string value
                std::string raw=obj.substr(vs+1,ve-vs-1);
                std::string decoded; decoded.reserve(raw.size());
                for(size_t i=0;i<raw.size();++i){
                    if(raw[i]=='\\' && i+1<raw.size()){
                        ++i;
                        if(raw[i]=='n') decoded+='\n';
                        else if(raw[i]=='t') decoded+='\t';
                        else decoded+=raw[i];
                    } else decoded+=raw[i];
                }
                // Convert UTF-8 to wide
                int wn=MultiByteToWideChar(CP_UTF8,0,decoded.c_str(),-1,nullptr,0);
                std::wstring ws(wn-1,L'\0');
                MultiByteToWideChar(CP_UTF8,0,decoded.c_str(),-1,ws.data(),wn);
                try{ int id=std::stoi(key); m_comments[id]=ws; } catch(...){}
                p=ve+2;
            }
        }
    }
}

// ── Comment dialog WndProc (static, communicates via GWLP_USERDATA) ───────────
struct CommentDlgData {
    HWND hEdit;
    bool accepted;
    bool done;
};

static LRESULT CALLBACK CommentDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    CommentDlgData* d = reinterpret_cast<CommentDlgData*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch(msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return 0;
    }
    case WM_COMMAND:
        if(d) {
            int cid = LOWORD(wp);
            if(cid == IDC_COMMENT_OK)     { d->accepted = true;  d->done = true; DestroyWindow(hwnd); return 0; }
            if(cid == IDC_COMMENT_CANCEL) { d->accepted = false; d->done = true; DestroyWindow(hwnd); return 0; }
        }
        break;
    case WM_KEYDOWN:
        if(wp == VK_ESCAPE && d) { d->accepted = false; d->done = true; DestroyWindow(hwnd); return 0; }
        break;
    case WM_CLOSE:
        if(d) { d->accepted = false; d->done = true; }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if(d) d->done = true; // signal the modal loop to exit
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ── ShowCommentDialog ─────────────────────────────────────────────────────────
// Opens a small modal window for entering/editing personal notes on a movie.
void AppWindow::ShowCommentDialog(int movieIdx) {
    if(movieIdx<0||(size_t)movieIdx>=m_movies.size()) return;
    int tid = m_movies[movieIdx].tmdb_id;

    // Get existing comment (if any)
    std::wstring initial;
    auto it = m_comments.find(tid);
    if(it != m_comments.end()) initial = it->second;

    // Register window class (once)
    static bool classRegistered = false;
    if(!classRegistered) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = CommentDlgProc;
        wc.hInstance = m_hInst;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE+1);
        wc.lpszClassName = L"MovieCommentDlg";
        RegisterClassExW(&wc);
        classRegistered = true;
    }

    CommentDlgData dlgData{nullptr, false, false};

    HWND hDlg = CreateWindowExW(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST,
        L"MovieCommentDlg",
        L"Notes",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 420, 200,
        m_hWnd, nullptr, m_hInst, &dlgData);
    if(!hDlg) return;

    HFONT dlgFont = CreateFontW(14,0,0,0,FW_NORMAL,0,0,0,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");

    // Multi-line edit control
    HWND hEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT",
        initial.c_str(),
        WS_CHILD|WS_VISIBLE|ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|ES_WANTRETURN,
        8, 10, 400, 110, hDlg, (HMENU)IDC_COMMENT_EDIT, m_hInst, nullptr);
    SendMessageW(hEdit, WM_SETFONT, (WPARAM)dlgFont, TRUE);
    SendMessageW(hEdit, EM_SETSEL, (WPARAM)-1, (LPARAM)-1); // caret to end
    dlgData.hEdit = hEdit;

    // OK button
    HWND hOK = CreateWindowExW(0, L"BUTTON", L"OK",
        WS_CHILD|WS_VISIBLE|BS_DEFPUSHBUTTON,
        150, 132, 80, 28, hDlg, (HMENU)IDC_COMMENT_OK, m_hInst, nullptr);
    SendMessageW(hOK, WM_SETFONT, (WPARAM)dlgFont, TRUE);

    // Cancel button
    HWND hCancel = CreateWindowExW(0, L"BUTTON", L"Cancel",
        WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,
        242, 132, 80, 28, hDlg, (HMENU)IDC_COMMENT_CANCEL, m_hInst, nullptr);
    SendMessageW(hCancel, WM_SETFONT, (WPARAM)dlgFont, TRUE);

    // Set title to movie name
    std::wstring dlgTitle = L"Notes \u2014 " + m_movies[movieIdx].wtitle;
    SetWindowTextW(hDlg, dlgTitle.c_str());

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

    // Modal message loop — runs until dlgData.done is set by the WndProc
    MSG msg2{};
    while(!dlgData.done && GetMessageW(&msg2, nullptr, 0, 0)) {
        // Escape key anywhere in the dialog cancels
        if(msg2.message == WM_KEYDOWN && msg2.wParam == VK_ESCAPE) {
            dlgData.accepted = false; dlgData.done = true;
            if(IsWindow(hDlg)) DestroyWindow(hDlg);
            break;
        }
        if(IsWindow(hDlg) && !IsDialogMessageW(hDlg, &msg2)) {
            TranslateMessage(&msg2);
            DispatchMessageW(&msg2);
        }
    }

    // Read text before window is gone
    std::wstring result;
    bool accepted = dlgData.accepted;
    if(accepted) {
        if(IsWindow(hDlg)) {
            int len = GetWindowTextLengthW(hEdit);
            result.resize(len);
            if(len > 0) GetWindowTextW(hEdit, result.data(), len+1);
            DestroyWindow(hDlg);
        }
    } else {
        if(IsWindow(hDlg)) DestroyWindow(hDlg);
    }

    DeleteObject(dlgFont);

    if(accepted) {
        if(result.empty()) m_comments.erase(tid);
        else               m_comments[tid]=result;
        SaveUserData();
        if(m_hGrid) InvalidateRect(m_hGrid,nullptr,FALSE);
    }
}
