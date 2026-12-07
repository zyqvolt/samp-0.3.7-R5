@echo off
rem build.bat - build the identical samp.dll on Windows, through WSL (Windows Subsystem for Linux, Ubuntu).
rem   build.bat          build (the first run also downloads the toolchain, about 2 GB)
rem   build.bat setup    install the Linux packages once (asks for your Ubuntu password)
rem   build.bat check    build, then compare with the official 0.3.7-R5 samp.dll
rem The result is build\binaries\Release\samp.dll. See README.md, "Building", way A.
setlocal
where wsl >nul 2>nul || (
  echo WSL is not installed. Open PowerShell as administrator, run:  wsl --install -d Ubuntu
  echo then restart Windows and run build.bat setup.
  exit /b 1
)
set "HERE=%~dp0"
for /f "usebackq delims=" %%p in (`wsl wslpath -a "%HERE:~0,-1%"`) do set "REPO=%%p"

if /i "%~1"=="setup" (
  wsl bash -lc "sudo dpkg --add-architecture i386 && sudo apt-get update && sudo apt-get install -y wine32 wine aria2 p7zip-full cabextract msitools python3 python3-pip git && python3 -m pip install --user capstone pefile"
  exit /b %errorlevel%
)

wsl bash -lc "cd '%REPO%' && git submodule update --init --recursive && ( [ -d ~/r5-tools/vs ] || bash tools/progress/setup-toolchain.sh ~/r5-tools ) && python3 tools/progress/build.py . ~/r5-tools"
if errorlevel 1 (
  echo.
  echo Build failed. If this is the first run, try:  build.bat setup
  exit /b 1
)
echo.
echo Built: build\binaries\Release\samp.dll

if /i "%~1"=="check" (
  wsl bash -lc "cd '%REPO%' && bash tools/progress/get-original.sh ~/r5-original && cmp ~/r5-original/samp.dll build/binaries/Release/samp.dll && echo IDENTICAL to the official 0.3.7-R5 samp.dll"
  exit /b %errorlevel%
)
