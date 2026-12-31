# Retro Movies

**Runs on Windows, Mac and Linux.** Ready-made downloads for each are on the [Releases page](https://github.com/NeHeGL/Retro-Movies/releases/latest). The Mac version hasn't been tried on a real Mac: if you have one, please test it and open an issue.

## Setup (from the source code)

You only need this if you'd rather build it yourself: download the source code (**Code**, then **Download ZIP**, or `git clone`).

Run `setup.bat` (Windows) or `sh setup.sh` (Linux, macOS). It prepares everything the first time, **builds the .exe** and can start it.
macOS is untested.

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
