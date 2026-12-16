@echo off
rem Builds FlowFile.asi with MSVC (no other dependency).
rem Run it from "x64 Native Tools Command Prompt for VS".
cd /d "%~dp0"
where cl >nul 2>nul || (echo Open "x64 Native Tools Command Prompt for VS" and run this again. & exit /b 1)
cl /nologo /std:c++17 /O2 /MT /LD /EHsc /utf-8 /D_CRT_SECURE_NO_WARNINGS flow_file.cpp /Fe:FlowFile.asi /link /NOLOGO user32.lib || (echo Build failed. & exit /b 1)
del /q flow_file.obj FlowFile.exp FlowFile.lib 2>nul
echo Done: FlowFile.asi
