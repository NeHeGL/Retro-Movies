#!/bin/sh
# build_linux.sh - builds Retro Movies as one program on Linux (and macOS): ./RetroMovies
# Needs the .NET SDK 8 or newer. On Ubuntu and Debian anything missing is installed for you.
# Tested on Ubuntu only; the Windows build is build_windows.bat.
cd "$(dirname "$0")" || exit 1
export DOTNET_CLI_TELEMETRY_OPTOUT=1 AVALONIA_TELEMETRY_OPTOUT=1

if command -v apt-get >/dev/null 2>&1; then
    need=""
    for p in libfontconfig1 libice6 libsm6 libx11-6 fonts-noto-color-emoji; do
        dpkg -s "$p" >/dev/null 2>&1 || need="$need $p"
    done
    if ! command -v dotnet >/dev/null 2>&1; then
        for v in 8.0 9.0 10.0; do
            if apt-cache show "dotnet-sdk-$v" >/dev/null 2>&1; then need="$need dotnet-sdk-$v"; break; fi
        done
    fi
    if [ -n "$need" ]; then
        echo "Installing:$need"
        sudo apt-get install -y $need || echo "Could not install. Run: sudo apt update && sudo apt install$need"
    fi
fi
if ! command -v dotnet >/dev/null 2>&1; then
    echo "The .NET SDK is needed: https://dotnet.microsoft.com/download (Fedora: sudo dnf install dotnet-sdk-8.0)"
    exit 1
fi

case "$(uname -s)-$(uname -m)" in
    Darwin-arm64) rid=osx-arm64 ;;
    Darwin-*)     rid=osx-x64 ;;
    *-aarch64)    rid=linux-arm64 ;;
    *)            rid=linux-x64 ;;
esac
dotnet publish Code/RetroMovies.csproj -c Release -r "$rid" --self-contained -p:PublishSingleFile=true \
    -p:IncludeNativeLibrariesForSelfExtract=true -p:EnableCompressionInSingleFile=true -p:DebugType=none \
    -o "build/$rid" --nologo -v q || exit 1
cp "build/$rid/RetroMovies" ./RetroMovies || exit 1
echo "Built: ./RetroMovies"
