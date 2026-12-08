@echo off
setlocal EnableExtensions

set "BUILD_TYPE=%~1"
if "%BUILD_TYPE%"=="" set "BUILD_TYPE=Release"
set "TARGET=%~2"

set "SCRIPT_DIR=%~dp0"
set "SRC_DIR=%SCRIPT_DIR%..\..\code"
set "OUT_DIR=%SCRIPT_DIR%out"

set "VS_DIR="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto vs_done
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS_DIR=%%i"
:vs_done

set "CLION_DIR="
for /d %%d in ("%ProgramFiles%\JetBrains\CLion*") do set "CLION_DIR=%%~d"

set "CMAKE_EXE="
for /f "delims=" %%i in ('where cmake 2^>nul') do if not defined CMAKE_EXE set "CMAKE_EXE=%%i"
if not defined CMAKE_EXE if defined VS_DIR if exist "%VS_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE_EXE=%VS_DIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined CMAKE_EXE if defined CLION_DIR if exist "%CLION_DIR%\bin\cmake\win\x64\bin\cmake.exe" set "CMAKE_EXE=%CLION_DIR%\bin\cmake\win\x64\bin\cmake.exe"
if not defined CMAKE_EXE goto no_tools

set "GEN_ARGS="
if exist "%OUT_DIR%\CMakeCache.txt" goto gen_done
if defined VS_DIR goto gen_done
where g++ >nul 2>nul || if defined CLION_DIR if exist "%CLION_DIR%\bin\mingw\bin\g++.exe" set "PATH=%CLION_DIR%\bin\mingw\bin;%PATH%"
where g++ >nul 2>nul || goto no_tools
set GEN_ARGS=-G "MinGW Makefiles"
where ninja >nul 2>nul && set GEN_ARGS=-G Ninja
:gen_done

set "LAST_TYPE="
if exist "%OUT_DIR%\.build_type" set /p LAST_TYPE=<"%OUT_DIR%\.build_type"
if not exist "%OUT_DIR%\CMakeCache.txt" goto configure
if /i "%LAST_TYPE%"=="%BUILD_TYPE%" goto build

:configure
echo ==^> Configuring (%BUILD_TYPE%) with %CMAKE_EXE%
"%CMAKE_EXE%" -S "%SRC_DIR%" -B "%OUT_DIR%" %GEN_ARGS% -DCMAKE_BUILD_TYPE=%BUILD_TYPE% || exit /b 1
(echo %BUILD_TYPE%)>"%OUT_DIR%\.build_type"

:build
set "TARGET_ARGS="
set "TARGET_NAME=all"
if defined TARGET set "TARGET_ARGS=--target %TARGET%"
if defined TARGET set "TARGET_NAME=%TARGET%"
echo ==^> Building %TARGET_NAME% (%BUILD_TYPE%)
"%CMAKE_EXE%" --build "%OUT_DIR%" --config %BUILD_TYPE% --parallel %TARGET_ARGS% || exit /b 1

echo ==^> OK: Windows build succeeded
echo     Output: %OUT_DIR%\bin
endlocal
exit /b 0

:no_tools
echo error: no C++ build tools found.
echo   Install Visual Studio 2022 with the "Desktop development with C++" workload
echo   (it includes CMake), for example:
echo     winget install Microsoft.VisualStudio.2022.BuildTools --override "--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive"
echo   or put CMake and MinGW-w64 g++ in PATH.
exit /b 1
