@echo off
rem Retro Movies: setup for Windows. Double-click for the menu, or name what you want: setup.bat app | build | shortcuts
rem It prepares what is needed the first time. The GitHub release is built with: setup.bat build
setlocal
cd /d "%~dp0"
set "DO=%~1"
if defined DO goto :go
echo.
echo   Retro Movies
echo.
echo     1. Start app
echo     2. Build .exe
echo     3. Add to Start menu and desktop
echo.
choice /c 123Q /n /m "  Pick a number, or Q to quit: "
if errorlevel 4 exit /b 0
if errorlevel 3 set "DO=shortcuts" & goto :go
if errorlevel 2 set "DO=build" & goto :go
if errorlevel 1 set "DO=app" & goto :go
:go
call :dispatch %2
set RC=%errorlevel%
rem a double-clicked window must not vanish before the problem can be read
if not "%RC%"=="0" if "%~1"=="" if not defined CI (
    echo.
    echo Something did not work. The messages above say why.
    pause
)
exit /b %RC%

:dispatch
set "DO=%DO:-=_%"
if /i "%DO%"=="app" goto :do_app
if /i "%DO%"=="build" goto :do_build
if /i "%DO%"=="shortcuts" goto :do_shortcuts
echo Use: setup.bat app | build | shortcuts
exit /b 2

:do_app
if not exist "RetroMovies.exe" call :build
if not exist "RetroMovies.exe" exit /b 1
start "" "RetroMovies.exe"
exit /b 0

:do_build
call :build %1
set RC=%errorlevel%
if not defined CI pause
exit /b %RC%

:do_shortcuts
goto :shortcuts

:shortcuts
if not exist "RetroMovies.exe" call :build
if not exist "RetroMovies.exe" exit /b 1
set "TARGET=%~dp0RetroMovies.exe"
set "ARGS="
powershell -NoProfile -Command "$w = New-Object -ComObject WScript.Shell; $to = if ($env:SETUP_SHORTCUT_DIR) { $env:SETUP_SHORTCUT_DIR } else { $null }; foreach ($p in 'Programs','Desktop') { $f = if ($to) { $to } else { [Environment]::GetFolderPath($p) }; $l = $w.CreateShortcut((Join-Path $f 'Retro Movies.lnk')); $l.TargetPath = $env:TARGET; $l.Arguments = $env:ARGS; $l.WorkingDirectory = (Get-Location).Path; $l.Save() }; 'Shortcuts added: Start menu and desktop'"
if not defined CI pause
exit /b 0

rem ---- build the program ----
:build
:: setup.bat -- builds RetroMovies.exe, one program that needs nothing installed to run.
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
exit /b %errorlevel%
