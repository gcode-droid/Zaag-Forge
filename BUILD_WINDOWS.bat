@echo off
setlocal
cd /d "%~dp0"
where cmake >nul 2>nul || (echo ERROR: CMake 3.22+ not found. & pause & exit /b 1)
where git >nul 2>nul || (echo ERROR: Git not found. Install Git for Windows. & pause & exit /b 1)
if not exist build mkdir build
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto failed
cmake --build build --config Release --target ZAAG_FORGE_VST3
if errorlevel 1 goto failed
echo.
echo BUILD COMPLETE.
echo VST3 output: build\ZAAG_FORGE_artefacts\Release\VST3\ZAAG FORGE.vst3
echo Copy that entire .vst3 folder into C:\Program Files\Common Files\VST3\
pause
exit /b 0
:failed
echo.
echo BUILD FAILED. Check the error above. Ensure Visual Studio 2022 C++ workload is installed.
pause
exit /b 1
