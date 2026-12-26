@echo off
setlocal
cd /d "%~dp0.."
set "VS="
for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%v"
if not defined VS exit /b 2
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist "Intermediate\Preview" mkdir "Intermediate\Preview"
if not exist "Preview" mkdir "Preview"
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /MP4 /DUNICODE /D_UNICODE /W4 /Fo"Intermediate\Preview\\" Tools\Preview\Preview.cpp Source\RPG\Core\*.cpp Source\RPG\Art\*.cpp Source\RPG\UI\*.cpp /Fe:Preview\AshTide.exe /link /SUBSYSTEM:WINDOWS /INCREMENTAL:NO
if errorlevel 1 exit /b 1
robocopy "Docs" "Preview" Play.txt /NFL /NDL /NJH /NJS >nul
if errorlevel 8 exit /b 1
robocopy "Content\Audio\samples" "Preview\Content\Audio\samples" *.wav /NFL /NDL /NJH /NJS >nul
if errorlevel 8 exit /b 1
robocopy "Content\Illustrations" "Preview\Content\Illustrations" *.png /NFL /NDL /NJH /NJS >nul
if errorlevel 8 exit /b 1
exit /b 0
