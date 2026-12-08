@echo off
rem Build (incrementally) and run the simulator or one of the examples
rem Usage: run - build and run Drones
rem run camera_handle - build and run one example
rem run Drones Debug - Debug build
rem run list - list everything that can be run
setlocal EnableExtensions

set "ROOT=%~dp0"
set "NAME=%~1"
if "%NAME%"=="" set "NAME=Drones"
if /i "%NAME%"=="list" goto list
set "CFG=%~2"
if "%CFG%"=="" set "CFG=Release"

if /i "%NAME%"=="Drones" goto name_ok
if exist "%ROOT%code\examples\%NAME%.cpp" goto name_ok
goto not_found
:name_ok

call "%ROOT%build\windows\build.bat" %CFG% %NAME% || goto failed

set "BIN_DIR=%ROOT%build\windows\out\bin"
if not exist "%BIN_DIR%\%NAME%.exe" goto not_found

echo ==^> Running %NAME%
pushd "%BIN_DIR%"
"%BIN_DIR%\%NAME%.exe"
set "RC=%ERRORLEVEL%"
popd
exit /b %RC%

:list
echo Drones
for %%f in ("%ROOT%code\examples\*.cpp") do echo %%~nf
exit /b 0

:not_found
echo error: unknown name "%NAME%". Valid names:
call :list
goto failed

:failed
rem Keep the window open when started by double-click (no arguments)
if "%~1"=="" echo %cmdcmdline% | findstr /i /c:"%~nx0" >nul && pause
exit /b 1
