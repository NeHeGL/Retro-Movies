#include "MovieData.h"
#include "Utils.h"
#include "resource.h"
#include <windows.h>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <set>

// ─────────────────────────────────────────────────────────────────────────────
//  Minimal recursive-descent JSON parser
// ─────────────────────────────────────────────────────────────────────────────
namespace {

struct JVal;
using JArr = std::vector<JVal>;
using JObj = std::vector<std::pair<std::string, JVal>>;

struct JVal {
    enum Kind { Null, Bool, Num, Str, Arr, Obj } kind = Null;
    bool        b = false;
    double      n = 0;
    std::string s;
    std::shared_ptr<JArr> arr;
    std::shared_ptr<JObj> obj;

    bool has(const std::string& k) const {
        if (kind != Obj) return false;
        for (auto& p : *obj) if (p.first == k) return true;
        return false;
    }
    const JVal& operator[](const std::string& k) const {
        static JVal null;
        if (kind != Obj) return null;
        for (auto& p : *obj) if (p.first == k) return p.second;
        return null;
    }
    const JVal& operator[](size_t i) const {
        static JVal null;
        if (kind != Arr || !arr || i >= arr->size()) return null;
        return (*arr)[i];
    }
    size_t size() const { return (kind == Arr && arr) ? arr->size() : 0; }
    const std::string& str() const { return s; }
    double num() const { return n; }
};

struct Parser {
    const char* p;
    const char* end;

    void skip() { while (p < end && (unsigned char)*p <= 32) ++p; }
    char peek() { skip(); return p < end ? *p : 0; }
    char get()  { skip(); return p < end ? *p++ : 0; }
    bool eat(char c) { if (peek() == c) { ++p; return true; } return false; }

    std::string parseStr() {
        std::string r;
        while (p < end && *p != '"') {
            if (*p == '\\') {
                ++p;
                switch (*p) {
                    case '"':  r += '"';  break;
                    case '\\': r += '\\'; break;
                    case '/':  r += '/';  break;
                    case 'n':  r += '\n'; break;
                    case 'r':  r += '\r'; break;
                    case 't':  r += '\t'; break;
                    case 'b':  r += '\b'; break;
                    case 'f':  r += '\f'; break;
                    case 'u': {
                        char hex[5]={0};
                        for (int i=0;i<4&&p+1<end;++i) hex[i]=*++p;
                        unsigned cp = (unsigned)strtoul(hex,nullptr,16);
                        if (cp < 0x80)       r += (char)cp;
                        else if (cp < 0x800) { r += (char)(0xC0|(cp>>6)); r += (char)(0x80|(cp&0x3F)); }
                        else                 { r += (char)(0xE0|(cp>>12)); r += (char)(0x80|((cp>>6)&0x3F)); r += (char)(0x80|(cp&0x3F)); }
                        break;
                    }
                    default: r += *p; break;
                }
                ++p;
            } else {
                r += *p++;
            }
        }
        if (p < end) ++p;
        return r;
    }

    JVal parseVal() {
        JVal v;
        char c = peek();
        if (c == '"') {
            ++p; v.kind = JVal::Str; v.s = parseStr();
        } else if (c == '{') {
            ++p; v.kind = JVal::Obj; v.obj = std::make_shared<JObj>();
            while (peek() != '}' && p < end) {
                eat('"');
                if (peek() == '"') ++p;
                std::string key = parseStr();
                eat(':');
                v.obj->push_back({key, parseVal()});
                eat(',');
            }
            eat('}');
        } else if (c == '[') {
            ++p; v.kind = JVal::Arr; v.arr = std::make_shared<JArr>();
            while (peek() != ']' && p < end) {
                v.arr->push_back(parseVal());
                eat(',');
            }
            eat(']');
        } else if (c == 't') { p+=4; v.kind=JVal::Bool; v.b=true; }
        else if (c == 'f') { p+=5; v.kind=JVal::Bool; v.b=false; }
        else if (c == 'n') { p+=4; v.kind=JVal::Null; }
        else {
            v.kind = JVal::Num;
            char* e;
            v.n = strtod(p, &e);
            p = e;
        }
        return v;
    }

    JVal parse() { return parseVal(); }
};

JVal parseJSON(const std::string& src) {
    Parser pr{src.c_str(), src.c_str() + src.size()};
    return pr.parse();
}

// Load a JSON that was embedded as an RCDATA resource.
std::string loadResource(WORD resourceId) {
    HRSRC hRes = FindResourceW(nullptr, MAKEINTRESOURCEW(resourceId), RT_RCDATA);
    if (!hRes) return {};
    HGLOBAL hGlob = LoadResource(nullptr, hRes);
    if (!hGlob) return {};
    DWORD sz = SizeofResource(nullptr, hRes);
    const char* ptr = static_cast<const char*>(LockResource(hGlob));
    if (!ptr || sz == 0) return {};
    return std::string(ptr, sz);
}

std::string readFile(const std::wstring& path) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return {};
    DWORD sz = GetFileSize(h, nullptr);
    std::string buf(sz, '\0');
    DWORD read = 0;
    ReadFile(h, buf.data(), sz, &read, nullptr);
    CloseHandle(h);
    return buf;
}

std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(len - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, w.data(), len);
    return w;
}

std::string toLower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

// Normalize a movie title to match boxoffice.json keys:
//   lowercase, strip punctuation (: - – — ' , . ! ? & ( )), collapse spaces
std::string normalizeTitle(const std::string& title) {
    std::string r = toLower(title);
    std::string out;
    out.reserve(r.size());
    for (size_t i = 0; i < r.size(); ) {
        unsigned char c = (unsigned char)r[i];
        // Handle UTF-8 encoded en-dash (–, U+2013 = E2 80 93)
        // and em-dash (—, U+2014 = E2 80 94) — replace with space
        if (c == 0xE2 && i+2 < r.size() &&
            (unsigned char)r[i+1] == 0x80 &&
            ((unsigned char)r[i+2] == 0x93 || (unsigned char)r[i+2] == 0x94)) {
            out += ' '; i += 3; continue;
        }
        // Strip these ASCII punctuation characters
        if (c == ':' || c == '-' || c == '\'' || c == ',' ||
            c == '.' || c == '!' || c == '?' || c == '&' ||
            c == '(' || c == ')') {
            out += ' '; ++i; continue;
        }
        out += (char)c; ++i;
    }
    // Collapse multiple spaces
    std::string result;
    result.reserve(out.size());
    bool prevSpace = false;
    for (char c : out) {
        if (c == ' ') { if (!prevSpace) { result += ' '; prevSpace = true; } }
        else { result += c; prevSpace = false; }
    }
    // Trim leading/trailing
    size_t s = result.find_first_not_of(' ');
    size_t e = result.find_last_not_of(' ');
    return (s == std::string::npos) ? "" : result.substr(s, e - s + 1);
}

} // anonymous namespace

// ─────────────────────────────────────────────────────────────────────────────
bool LoadMovies(const std::wstring& /*jsonPath*/,
                const std::wstring& /*boxofficePath*/,
                std::vector<Movie>& out)
{
    // Load movie catalog from embedded resource (compiled into the exe).
    std::string src = loadResource(IDR_TMDB_JSON);
    if (src.empty()) return false;

    JVal root = parseJSON(src);
    if (root.kind != JVal::Arr) return false;

    out.clear();
    out.reserve(root.size());

    for (size_t i = 0; i < root.size(); ++i) {
        const JVal& obj = root[i];
        if (obj.kind != JVal::Obj) continue;

        Movie m;
        m.tmdb_id    = (int)obj["tmdb_id"].num();
        m.title      = obj["title"].str();
        m.wtitle     = utf8_to_wide(m.title);
        m.year       = (int)obj["year"].num();
        m.decade     = obj["decade"].str();
        m.desc       = obj["desc"].str();
        m.wdesc      = utf8_to_wide(m.desc);
        m.poster     = obj["poster"].str();
        m.rating     = obj["rating"].num();
        m.vote_count = (int)obj["vote_count"].num();
        m.popularity = obj["popularity"].num();
        m.director   = obj["director"].str();
        // cast can be a JSON array ["Name1","Name2",...] or legacy string
        {
            const JVal& castVal = obj["cast"];
            if (castVal.kind == JVal::Arr) {
                for (size_t ci = 0; ci < castVal.size(); ++ci) {
                    if (ci > 0) m.cast_str += ", ";
                    m.cast_str += castVal[ci].str();
                }
            } else {
                m.cast_str = castVal.str();
            }
        }
        m.keywords   = obj["keywords"].str();
        m.series     = obj["series"].str();

        const JVal& gArr = obj["genres"];
        for (size_t g = 0; g < gArr.size(); ++g)
            m.genres.push_back(gArr[g].str());

        out.push_back(std::move(m));
    }

    // --- Bayesian weighted rating (IMDb-style) ---
    // Pulls low-vote-count movies toward the mean to prevent small-sample outliers
    // ranking above well-known high-rated films.
    // Formula: W = (v / (v + m)) * R + (m / (v + m)) * C
    //   R = movie's raw rating, v = vote count
    //   m = minimum votes threshold (500), C = mean rating of all movies
    {
        const int    MIN_VOTES = 500;
        double sumR = 0; int cnt = 0;
        for (auto& m : out) if (m.vote_count > 0) { sumR += m.rating; cnt++; }
        double C = cnt > 0 ? sumR / cnt : 7.0; // global mean
        for (auto& m : out) {
            int v = m.vote_count;
            double R = m.rating;
            m.rating = (v / (double)(v + MIN_VOTES)) * R
                     + (MIN_VOTES / (double)(v + MIN_VOTES)) * C;
        }
    }

    // --- Load boxoffice.json (embedded resource) and merge revenue ---
    std::string bosrc = loadResource(IDR_BOXOFFICE_JSON);
    if (!bosrc.empty()) {
        JVal boRoot = parseJSON(bosrc);
        if (boRoot.kind == JVal::Obj) {
            std::map<std::string, long long> revMap;
            for (auto& kv : *boRoot.obj) {
                long long rev = (long long)kv.second["worldwide"].num();
                if (rev > 3000000000LL) rev = 0;
                revMap[kv.first] = rev;
            }
            for (auto& m : out) {
                // Use same normalization as boxoffice.json keys:
                // lowercase + strip punctuation (: - – — ' , . ! ? & ( ))
                std::string key = normalizeTitle(m.title);
                auto it = revMap.find(key);
                if (it != revMap.end())
                    m.revenue = it->second;
            }
        }
    }

    // --- Compute CPI-adjusted (2024 dollar) revenue ---
    for (auto& m : out) {
        m.adj_revenue = (m.revenue > 0)
            ? (long long)(m.revenue * cpiMultiplier(m.year))
            : 0LL;
    }

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
std::vector<std::string> GetAllGenres(const std::vector<Movie>& movies) {
    std::set<std::string> seen;
    for (auto& m : movies)
        for (auto& g : m.genres)
            seen.insert(g);
    return { seen.begin(), seen.end() };
}
