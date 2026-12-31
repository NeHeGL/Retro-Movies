@echo off
:: build_windows.bat -- builds RetroMovies.exe, one program that needs nothing installed to run.
:: Requires the .NET SDK 8 or newer; offers to install it with winget when it is missing.
:: The GitHub "Release" workflow runs this same script.
setlocal
cd /d "%~dp0"
set "DOTNET_CLI_TELEMETRY_OPTOUT=1"
set "AVALONIA_TELEMETRY_OPTOUT=1"

dotnet --list-sdks 2>nul | findstr /b "10." >nul
if errorlevel 1 if not defined CI (
    echo The .NET 10 SDK was not found.
    choice /m "Install the .NET 10 SDK now with winget"
    if errorlevel 2 goto :fail
    winget install -e --id Microsoft.DotNet.SDK.10 --accept-package-agreements --accept-source-agreements
    set "PATH=%ProgramFiles%\dotnet;%PATH%"
)

echo Building RetroMovies.exe...
dotnet publish Code\RetroMovies.csproj -c Release -r win-x64 --self-contained -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true -p:EnableCompressionInSingleFile=true -p:DebugType=none -o build\windows --nologo -v q
if errorlevel 1 goto :fail
copy /Y build\windows\RetroMovies.exe RetroMovies.exe >nul
if errorlevel 1 goto :fail

echo.
echo Done: %cd%\RetroMovies.exe
exit /b 0

:fail
echo.
echo Build failed - see the messages above.
exit /b 1
