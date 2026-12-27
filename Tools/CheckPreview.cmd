@echo off
setlocal
cd /d "%~dp0.."
set "VS="
for /f "usebackq tokens=*" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%v"
if not defined VS exit /b 2
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if not exist "Intermediate\Voyage" mkdir "Intermediate\Voyage"
cl /nologo /std:c++20 /utf-8 /EHsc /O2 /W4 /WX /Fo"Intermediate\Voyage\\" tests\PreviewInput.cpp /Fe:Intermediate\Voyage\previewcheck.exe
if errorlevel 1 exit /b 1
Intermediate\Voyage\previewcheck.exe %*
exit /b %ERRORLEVEL%
