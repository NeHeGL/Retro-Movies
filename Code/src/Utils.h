#pragma once
#include <windows.h>
#include <string>

inline std::wstring s2w(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(n - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), n);
    return w;
}

// ── Layout constants ────────────────────────────────────────────────────────
static const int SPLITTER_W  = 0;     // no splitter — sidebar removed
static const int HEADER_H    = 68;    // title + subtitle banner
static const int TOOLBAR_H   = 48;    // sort/filter toolbar row
static const int SEARCH_H    = 48;    // search bar row
static const int DETAIL_H    = 0;     // no bottom detail panel
static const int BTN_H       = 30;
static const int BTN_GAP     = 6;
static const int SECTION_H   = 40;    // genre section header height
static const int SIDEBAR_W   = 0;     // no sidebar

// ── Card grid dimensions ───────────────────────────────────────────────────
// Card layout (top→bottom):
//   POSTER_H  — poster image
//   TITLE_H   — title text (up to 2 lines, 12px)
//   META_H    — year + revenue on one line
//   DESC_H    — description text (max ~4 lines at 12px, 300-char descriptions)
//   (no action bar — rating badge shown as overlay on poster top-right)
//
static const int POSTER_H    = 260;   // poster image area
static const int TITLE_H     = 32;    // title (up to 2 lines at 12px bold)
static const int META_H      = 18;    // year | revenue
static const int DESC_H      = 132;   // 8 lines at 12px (≈16px line height) — fits longest 300-char descriptions
static const int ACTIONS_H   = 0;     // action bar removed — use right-click or click to rate
static const int CARD_PAD    = 6;     // internal card padding

static const int CARD_W      = 220;   // card width  — 4-5 per row at 1080p
static const int CARD_H      = POSTER_H + TITLE_H + META_H + DESC_H + ACTIONS_H + CARD_PAD * 2;
static const int CARD_GAP    = 14;
static const int CARD_MARGIN = 16;

// ── Revenue formatter ──────────────────────────────────────────────────────
inline std::wstring fmtRevenue(long long r) {
    if (r <= 0) return L"";
    wchar_t b[32];
    if (r >= 1000000000LL) { swprintf_s(b, L"$%.2fB", r / 1e9); return b; }
    if (r >= 1000000LL)    { swprintf_s(b, L"$%.0fM", r / 1e6); return b; }
    swprintf_s(b, L"$%lld", r); return b;
}

// ── CPI inflation multipliers (1970–2024, base=2024) ──────────────────────
inline double cpiMultiplier(int year) {
    static const struct { int y; double m; } tbl[] = {
        {1970,7.90},{1971,7.57},{1972,7.34},{1973,6.91},{1974,6.20},
        {1975,5.68},{1976,5.47},{1977,5.21},{1978,4.84},{1979,4.38},
        {1980,3.83},{1981,3.50},{1982,3.33},{1983,3.23},{1984,3.10},
        {1985,2.99},{1986,2.94},{1987,2.83},{1988,2.72},{1989,2.59},
        {1990,2.45},{1991,2.35},{1992,2.28},{1993,2.22},{1994,2.17},
        {1995,2.11},{1996,2.05},{1997,2.01},{1998,1.98},{1999,1.94},
        {2000,1.88},{2001,1.83},{2002,1.80},{2003,1.76},{2004,1.71},
        {2005,1.66},{2006,1.60},{2007,1.56},{2008,1.50},{2009,1.51},
        {2010,1.48},{2011,1.43},{2012,1.40},{2013,1.38},{2014,1.36},
        {2015,1.36},{2016,1.34},{2017,1.30},{2018,1.27},{2019,1.24},
        {2020,1.24},{2021,1.18},{2022,1.08},{2023,1.03},{2024,1.00},
    };
    for (auto& e : tbl)
        if (e.y == year) return e.m;
    if (year < 1970) return 7.90;
    return 1.00;
}
