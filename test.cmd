@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
cd /d "%~dp0"
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /MT tests.cpp /Fe:Tests.exe user32.lib gdi32.lib comdlg32.lib /link /SUBSYSTEM:CONSOLE

Tests.exe
