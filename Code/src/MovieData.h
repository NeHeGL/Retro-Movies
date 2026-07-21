#pragma once
#include <string>
#include <vector>
#include <map>

// User's personal rating for a movie
enum class UserRating { None = 0, Love, Like, Dislike, Barf, Meh };

struct Movie {
    int         tmdb_id   = 0;
    std::string title;
    std::wstring wtitle;
    int         year      = 0;
    std::string decade;
    std::vector<std::string> genres;
    std::string desc;
    std::wstring wdesc;
    std::string poster;
    double      rating    = 0.0;
    int         vote_count= 0;
    double      popularity= 0.0;
    std::string director;
    std::string cast_str;
    std::string keywords;   // franchise/character keywords e.g. "Indiana Jones"
    std::string series;     // series/franchise name e.g. "Indiana Jones", "Jurassic Park"
    long long   revenue   = 0;     // from boxoffice.json
    long long   adj_revenue = 0;   // inflation-adjusted to 2024 dollars

    // Primary genre — first in list (curated directly in tmdb_movies.json)
    std::string primaryGenre() const {
        return genres.empty() ? "Other" : genres[0];
    }
};

// Load movies from tmdb_movies.json and merge revenue from boxoffice.json
bool LoadMovies(const std::wstring& jsonPath,
                const std::wstring& boxofficePath,
                std::vector<Movie>& out);

// All unique genres found in loaded movies
std::vector<std::string> GetAllGenres(const std::vector<Movie>& movies);
