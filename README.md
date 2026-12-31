# Retro Movies

<img src="app_image.jpg" alt="Retro Movies screenshot" width="100%">

Retro Movies is a Windows desktop app for families who love classic films and want a simple way to keep track of what they have watched, what they want to revisit, and what they want to recommend next.

The app helps you:
- browse a curated collection of classic movies
- mark titles as watched
- rate movies and leave comments
- sort and filter by genre, title, year, and box office revenue
- keep your personal movie notes in one place

## Features

- Discover classic movies with poster previews and metadata
- Track watched titles without losing your place
- Save ratings and comments for each movie
- Sort by genre, alphabetical order, newest/oldest year, and revenue
- Lightweight desktop experience built with C++ and Win32

Watched status, ratings, and comments are saved to `%APPDATA%\RetroMovies\userdata.json` and persist across app updates.

## Building

### Requirements
- Windows
- CMake 3.20 or newer
- Visual Studio 2022 with C++ build tools

### Quick build (recommended)

Run **`build_windows.bat`** from the project root. It finds your VS/Build Tools installation automatically, configures CMake, builds a Release x64 binary, and copies `RetroMovies.exe` to the project root.

**If you don't have an MSVC toolchain installed yet**, `build_windows.bat` detects that and offers to install "Build Tools for Visual Studio 2022" for you via `winget` (asks for confirmation first, since it's a multi-GB download).

### Manual build

```powershell
cmake -S Code -B build -A x64
cmake --build build --config Release
```

The resulting executable will be written to:

```text
build/Release/RetroMovies.exe
```

## Release workflow

This repository's GitHub Actions workflow builds a Windows release artifact and attaches it to a GitHub Release, triggered manually via `workflow_dispatch` with a version number — the same process used by every other published NeHe Productions app.

## Project structure

- Code/src - application source code
- Code/resources - Windows resources
- boxoffice.json - box office revenue data
- tmdb_movies.json - movie catalog data

## Support

If you find this project useful, you can support my work on [Ko-fi](https://ko-fi.com/nehegl).

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/nehegl)
