@echo off
rem Builds and runs every test with MSVC, the .asi beside a stand-in ViceHook.dll included.
rem Run build.bat first, in the same "x64 Native Tools Command Prompt for VS". Another .asi can be given: windows.bat FILE
setlocal
set "ASI=%~f1"
if "%~1"=="" set "ASI=%~dp0..\FullyUnfucked.asi"
cd /d "%~dp0"
where cl >nul 2>nul || (echo Open "x64 Native Tools Command Prompt for VS" and run this again. & exit /b 1)
if not exist "%ASI%" (echo Run build.bat first. & exit /b 1)
set "CC=cl /nologo /std:c++17 /O1 /W4 /WX /MT /EHsc /utf-8 /D_CRT_SECURE_NO_WARNINGS"
if not exist out mkdir out
%CC% test_unfuck.cpp /Fo:out\ /Fe:out\test_unfuck.exe /link /NOLOGO || exit /b 1
%CC% test_plugin.cpp /Fo:out\ /Fe:out\test_plugin.exe /link /NOLOGO || exit /b 1
for %%k in (MODERN NOHINT VISE TOOOLD) do (
  if not exist out\%%k mkdir out\%%k
  %CC% /LD /DHOOK_%%k fake_hook.cpp /Fo:out\%%k\ /Fe:out\%%k\ViceHook.dll /link /NOLOGO || exit /b 1
)
.\out\test_unfuck.exe || exit /b 1
.\out\test_plugin.exe "%ASI%" out || exit /b 1
