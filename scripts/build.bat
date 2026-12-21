@echo off
rem Builds Kush and its tests into build\ on Windows with Visual Studio's compiler (2022 or newer,
rem the "Desktop development with C++" workload or Build Tools). Ninja is used if it's there.
setlocal
set "vswhere=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%vswhere%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "vs=%%i"
if not defined vs (echo Visual Studio with C++ tools not found & exit /b 1)
call "%vs%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0.."
if exist build\CMakeCache.txt goto build
set "generator="
where ninja >nul 2>nul && set "generator=-G Ninja"
cmake -S . -B build %generator% -DCMAKE_BUILD_TYPE=Release || exit /b 1
:build
cmake --build build --parallel --config Release --target Kush KushTests
