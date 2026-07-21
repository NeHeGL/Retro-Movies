#pragma once
#include <windows.h>
#include <commctrl.h>
#include <wininet.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <functional>
#include <thread>
#include <mutex>
#include <atomic>
#include "MovieData.h"
#include "Utils.h"

// ── Control IDs ──────────────────────────────────────────────────────────────
#define IDC_SEARCH_EDIT     202

// View/Sort toolbar buttons
#define IDC_VIEW_GENRE      240
#define IDC_VIEW_AZ         241
#define IDC_VIEW_YEAR_NEW   242
#define IDC_VIEW_YEAR_OLD   243
#define IDC_VIEW_REVENUE    245

// Grid panel
#define IDC_GRID_PANEL      260

// Comment dialog controls
#define IDC_COMMENT_EDIT    300
#define IDC_COMMENT_OK      301
#define IDC_COMMENT_CANCEL  302

// Message from poster loader thread
#define WM_POSTER_READY     (WM_USER + 100)

// ── Inline action hit zones (relative to card bottom-left, within ACTIONS_H strip) ──
// Layout: [❤][👍][👎][🤮]  [Watched]  [💬]
// Each emoji btn: 34px wide, 28px tall; Watched: 60px; Comment: 28px
static const int ACT_BTN_W   = 34;   // emoji button width
static const int ACT_BTN_H   = 28;   // button height
static const int ACT_WATCH_W = 60;   // "Watched" button width
static const int ACT_COMM_W  = 28;   // comment button width

// ── Enums ────────────────────────────────────────────────────────────────────
enum class ViewMode  { ByGenre, ByAZ, ByYearNew, ByYearOld, ByRevenue };

// Which part of the inline action bar the user clicked
enum class ActionHit { None, Love, Like, Dislike, Barf, Watched, Comment };

// ── Data structures ──────────────────────────────────────────────────────────
struct PosterEntry {
    HBITMAP  bmp     = nullptr;
    bool     tried   = false;
    bool     loading = false;
};

struct GenreSection {
    std::wstring name;
    std::vector<int> indices;   // indices into m_filtered
    int yOffset = 0;            // pixel y of section top in grid
};

// ── AppWindow ────────────────────────────────────────────────────────────────
class AppWindow {
public:
    AppWindow();
    ~AppWindow();
    bool Create(HINSTANCE hInst, int nCmdShow);
    void Run();

private:
    HINSTANCE   m_hInst   = nullptr;
    HWND        m_hWnd    = nullptr;
    HWND        m_hSearch = nullptr;
    HWND        m_hGrid   = nullptr;

    // ── Toolbar view buttons ──────────────────────────────────────────────
    std::vector<HWND> m_viewButtons;

    // ── Movie data ────────────────────────────────────────────────────────
    std::vector<Movie>        m_movies;
    std::vector<int>          m_filtered;
    std::vector<GenreSection> m_sections;

    ViewMode     m_viewMode   = ViewMode::ByGenre;
    std::wstring m_searchText;

    // ── User data (keyed by tmdb_id) ──────────────────────────────────────
    std::set<int>               m_watched;   // watched tmdb_ids
    std::set<int>               m_skipping;  // "not interested" tmdb_ids
    std::map<int, UserRating>   m_ratings;   // tmdb_id → rating
    std::map<int, std::wstring> m_comments;  // tmdb_id → comment text

    // ── Fonts + brushes ───────────────────────────────────────────────────
    HFONT   m_fontUI      = nullptr;  // 15px regular
    HFONT   m_fontBold    = nullptr;  // 15px bold
    HFONT   m_fontSmall   = nullptr;  // 12px regular
    HFONT   m_fontTitle   = nullptr;  // 20px bold  (section headers)
    HFONT   m_fontCard    = nullptr;  // 13px bold  (card title)
    HFONT   m_fontEmoji   = nullptr;  // 20px for emoji buttons in action bar
    HBRUSH  m_brBg        = nullptr;  // main background
    HBRUSH  m_brCard      = nullptr;  // card background
    HBRUSH  m_brToolbar   = nullptr;  // toolbar background

    // ── Scroll + hover + selection ────────────────────────────────────────
    int     m_scrollPos   = 0;
    int     m_hoverCard   = -1;
    int     m_selectedIdx = -1;       // card with action panel open
    bool    m_updatingComment = false;

    // ── Poster cache ──────────────────────────────────────────────────────
    std::vector<PosterEntry>  m_posters;
    std::mutex                m_posterMtx;
    std::atomic<int>          m_activeDownloads{0};
    static constexpr int      MAX_DOWNLOADS = 12;

    // ── Window procs ──────────────────────────────────────────────────────
    static LRESULT CALLBACK WndProc (HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK GridProc(HWND, UINT, WPARAM, LPARAM);
    LRESULT HandleMsg (HWND, UINT, WPARAM, LPARAM);
    LRESULT HandleGrid(HWND, UINT, WPARAM, LPARAM);

    // ── Setup ─────────────────────────────────────────────────────────────
    void CreateControls();
    void DoLayout(int cx, int cy);
    void LoadData();

    // ── Filter + sort ─────────────────────────────────────────────────────
    void ApplyFilter();
    void BuildSections();
    void RefreshGrid();
    void SetViewMode(ViewMode vm);
    void OnSearchChange();

    // ── User interaction ──────────────────────────────────────────────────
    void ToggleWatched(int movieIdx);
    void SetRating(int movieIdx, UserRating r);
    void ShowCommentDialog(int movieIdx);
    void ShowWatchedDialog(int movieIdx);   // combined rating + comment popup on click
    void UpdateStats();

    // ── Inline action panel (drawn inside card) ───────────────────────────
    // Hit-test the action bar inside the selected card.
    // actionsRect = the ACTIONS_H strip at the bottom of the card (grid coords)
    ActionHit HitTestActions(int mx, int my, RECT actionsRect) const;
    void PaintActionBar(HDC hdc, int movieIdx, RECT actionsRect) const;

    // Stubs kept for old call sites
    void CreateCardButtons()   {}
    void HideCardButtons()     {}
    void HighlightCardButtons(int) {}
    void HighlightRatingButtons()  {}
    void UpdateDetailControls()    {}
    int  m_actionCard = -1;  // unused but referenced in old code

    // ── Toolbar button helpers ────────────────────────────────────────────
    HWND MakeButton(HWND parent, const wchar_t* text, int id,
                    int x, int y, int w, int h, bool bold = false);
    void HighlightViewButton(ViewMode vm);

    // ── Painting ──────────────────────────────────────────────────────────
    void PaintHeader(HDC hdc, RECT rc);
    void PaintToolbar(HDC hdc, RECT rc);
    void PaintGrid(HDC hdc, HWND hwnd);
    void PaintCard(HDC hdc, int movieIdx, RECT cardRect, bool hover, bool selected);
    void PaintSectionHeader(HDC hdc, const std::wstring& name, RECT rc);

    // ── Persistence ───────────────────────────────────────────────────────
    std::wstring UserDataPath();
    void LoadUserData();
    void SaveUserData();

    // ── Poster loading ────────────────────────────────────────────────────
    void RequestPoster(int movieIdx);
    HBITMAP LoadPosterFromFile(const std::wstring& path);
    std::wstring PosterCachePath(int movieIdx);

    // ── Grid geometry ─────────────────────────────────────────────────────
    int  GridCols(int gridWidth) const;
    int  GridTotalHeight(int gridWidth) const;
    bool CardRectAt(int sectionIdx, int cardInSection, int gridWidth,
                    int scrollPos, RECT& out) const;
    int  HitTestCard(int mx, int my, int gridWidth, int scrollPos,
                     int& outMovieIdx) const;

    // ── Search edit subclass ──────────────────────────────────────────────
    static LRESULT CALLBACK SearchEditProc(HWND, UINT, WPARAM, LPARAM,
                                           UINT_PTR, DWORD_PTR);
};
