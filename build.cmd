@echo off
rem Configure and build the 32-bit host with MSVC + Ninja. The compiler itself is
rem the 64-bit-hosted one (amd64_x86): the 32-bit cl.exe runs out of heap on a
rem 400-function chunk of the full lift (C1002 in pass 2).
rem Needs Visual Studio 2022 (any edition, or the Build Tools) with the C++ x86 tools.
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo Visual Studio 2022 not found & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvarsall.bat" amd64_x86 >nul || exit /b 1
if not defined BUILD_TYPE set "BUILD_TYPE=RelWithDebInfo"
if defined SWGB_CC_ROOT (
  if not defined BUILD_DIR set "BUILD_DIR=%SWGB_CC_ROOT%\build"
  if not defined PCRECOMP set "PCRECOMP=%~dp0..\pcrecomp"
) else (
  if not defined BUILD_DIR set "BUILD_DIR=build"
)
if defined SWGB_CC_ROOT (
  cmake -S . -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%BUILD_TYPE% %CMAKE_ARGS% "-DPCRECOMP:PATH=%PCRECOMP%" -DSWGB_CC=ON "-DSWGB_GEN_DIR:PATH=%SWGB_CC_ROOT%\src\recomp\gen" || exit /b 1
) else (
  if exist "%BUILD_DIR%\CMakeCache.txt" (
    findstr /x /c:"SWGB_BUILD_CC:INTERNAL=ON" "%BUILD_DIR%\CMakeCache.txt" >nul
    if not errorlevel 1 goto wrong_edition
  )
  if not exist "%BUILD_DIR%\build.ninja" cmake -S . -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=%BUILD_TYPE% %CMAKE_ARGS% || exit /b 1
)
cmake --build "%BUILD_DIR%" %*
exit /b %errorlevel%

:wrong_edition
echo This is a Clone Campaigns build directory. Set SWGB_CC_ROOT or choose a separate BUILD_DIR.
exit /b 1
