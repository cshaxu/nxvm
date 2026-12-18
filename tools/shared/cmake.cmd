@echo off
rem Called inside the caller's setlocal. Keep CMake and CTest together.
if defined NXVM_CMAKE_BIN (
    call :check
    if not errorlevel 1 goto found
    goto missing
)
for /f "delims=" %%G in ('where.exe cmake.exe 2^>nul') do (
    set "NXVM_CMAKE_BIN=%%~dpG"
    call :check
    if not errorlevel 1 goto found
)
:missing
echo CMake and CTest 4.4.1 required. Set NXVM_CMAKE_BIN. 1>&2
exit /b 1
:check
for %%G in (cmake ctest) do (
    if not exist "%NXVM_CMAKE_BIN%\%%G.exe" exit /b 1
    call :version %%G || exit /b 1
)
exit /b 0
:found
if "%~1"=="--print" set NXVM_CMAKE_BIN
set "PATH=%NXVM_CMAKE_BIN%;%PATH%"
exit /b 0
:version
for /f "tokens=1,2,3" %%a in ('""%NXVM_CMAKE_BIN%\%1.exe" --version"') do (
    if "%%a %%b %%c"=="%1 version 4.4.1" exit /b 0
    exit /b 1
)
exit /b 1
