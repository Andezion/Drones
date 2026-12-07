@echo off
rem Native Windows build of the simulator.
rem Needs CMake and either Visual Studio (C++ workload) or MinGW-w64 in PATH.
rem Usage: build\windows\build.bat [Release|Debug]
rem Output: build\windows\out\  (Visual Studio puts files in out\Release or out\Debug)
setlocal

set "BUILD_TYPE=%~1"
if "%BUILD_TYPE%"=="" set "BUILD_TYPE=Release"

set "SCRIPT_DIR=%~dp0"
set "SRC_DIR=%SCRIPT_DIR%..\..\code"
set "OUT_DIR=%SCRIPT_DIR%out"

where cmake >nul 2>nul || (echo error: cmake not found in PATH & exit /b 1)

echo ==^> Configuring (%BUILD_TYPE%)
cmake -S "%SRC_DIR%" -B "%OUT_DIR%" -DCMAKE_BUILD_TYPE=%BUILD_TYPE% || exit /b 1

echo ==^> Building
cmake --build "%OUT_DIR%" --config %BUILD_TYPE% --parallel || exit /b 1

echo ==^> OK: Windows build succeeded
echo     Output: %OUT_DIR%
endlocal
