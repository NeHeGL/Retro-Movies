# Retro Movies

## Easy setup (from the source code)

Download the source (**Code**, then **Download ZIP**) and unzip it. Then:

- **Windows:** double-click `setup.bat`.
- **Linux and macOS:** run `sh setup.sh`.

A small window offers **Start app**, **Build single program** and **Add shortcuts**. It installs what is needed, and asks before installing Python or other tools.
The menu itself runs on Python; if you only want to build, you can run the build script directly instead.

<img src="app_image.jpg" alt="Retro Movies screenshot" width="100%">

Retro Movies is a desktop app for Windows, Linux and macOS, for families who love classic films and want a simple way to keep track of what they have watched, what they want to revisit, and what they want to recommend next.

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
- The same program on Windows, Linux and macOS, built with C# and [Avalonia](https://avaloniaui.net/)

Watched status, ratings, and comments are saved to `%APPDATA%\RetroMovies\userdata.json` on Windows (`~/.config/RetroMovies` on Linux, `~/Library/Application Support/RetroMovies` on macOS) and persist across app updates. Version 2 reads what version 1 saved.

**Windows** is tested most. **Linux** is tested on Ubuntu. **macOS** is untested.

## What's New

### v2.0.0

- Rewritten, so the same program runs on Windows, Linux and macOS.
- Reads the watched list, ratings and notes saved by version 1.
- Follows the Windows display scaling.
- The download is larger, because it carries .NET with it.

## Building

### Windows

Run **`build_windows.bat`** from the project root. It needs the .NET 10 SDK (it offers to install it) and produces `RetroMovies.exe`.

### Linux and macOS

```sh
sh build_linux.sh    # Linux; on Ubuntu and Debian it installs what is missing
sh build_mac.sh      # macOS, untested: needs the .NET SDK
```

Then run `./RetroMovies`.

## Release workflow

This repository's GitHub Actions workflow builds a Windows release artifact and attaches it to a GitHub Release, triggered manually via `workflow_dispatch` with a version number — the same process used by every other published NeHe Productions app.

## Project structure

- Code - the C# source (`RetroMovies.csproj`)
- Code/resources - icons
- boxoffice.json - box office revenue data
- tmdb_movies.json - movie catalog data

## Support

If you find this project useful, you can support my work on [Ko-fi](https://ko-fi.com/nehegl).

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/nehegl)
