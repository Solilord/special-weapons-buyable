@echo off
rem Builds special-weapons-buyable.asi into build\ with Visual Studio 2022 (C++ x64 tools).
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -version [17.0^,18.0^) -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS echo Visual Studio C++ tools not found & exit /b 1
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /std:c++20 /W4 /WX /O2 /EHsc /MT /LD /utf-8 /Isdk src\special_weapons.cpp /Fo:build\special-weapons-buyable.obj /Fe:build\special-weapons-buyable.asi /link /NOLOGO || exit /b 1
copy /y config\special-weapons-buyable.ini build\ >nul
echo Done: build\
if /i not "%~1"=="test" exit /b 0
if not exist build\test mkdir build\test
cl /nologo /std:c++20 /W4 /O2 /EHsc /MT /utf-8 /Isdk /Isrc tests\test_special_weapons.cpp /Fo:build\test\ /Fe:build\test\test.exe /link /NOLOGO || exit /b 1
build\test\test.exe build\special-weapons-buyable.asi build\test
exit /b %errorlevel%
