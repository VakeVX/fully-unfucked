@echo off
rem Builds FullyUnfucked.asi with MSVC (no other dependency).
rem Run it from "x64 Native Tools Command Prompt for VS".
cd /d "%~dp0"
where cl >nul 2>nul || (echo Open "x64 Native Tools Command Prompt for VS" and run this again. & exit /b 1)
cl /nologo /std:c++17 /O2 /W4 /MT /LD /EHsc /utf-8 /D_CRT_SECURE_NO_WARNINGS src\plugin.cpp /Fe:FullyUnfucked.asi /link /NOLOGO || (echo Build failed. & exit /b 1)
del /q plugin.obj FullyUnfucked.exp FullyUnfucked.lib 2>nul
echo Done: FullyUnfucked.asi
