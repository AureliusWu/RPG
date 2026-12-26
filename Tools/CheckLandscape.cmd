@echo off
setlocal
cd /d "%~dp0.."
set "VS="
for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%v"
if not defined VS exit /b 2
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist "Intermediate\Landscape" mkdir "Intermediate\Landscape"
set "SAN="
if /i "%ASHTIDE_ASAN%"=="1" (
    set "SAN=/fsanitize=address /Zi /FdIntermediate\Landscape\tide.pdb /FS"
    set "ASAN_OPTIONS=halt_on_error=true"
)
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /W4 /WX /MP3 /MT %SAN% /Fo"Intermediate\Landscape\\" tests\Landscape.cpp Source\RPG\Core\*.cpp Source\RPG\Art\*.cpp Source\RPG\UI\*.cpp /Fe:Intermediate\Landscape\landscape.exe /link /INCREMENTAL:NO
if errorlevel 1 exit /b 1
Intermediate\Landscape\landscape.exe %*
exit /b %ERRORLEVEL%
