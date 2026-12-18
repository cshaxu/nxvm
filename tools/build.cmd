@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "product=%~1"
set "wait=1"
if /i "%product%"=="--no-pause" (
    set "product=all"
    set "wait=0"
)
if not defined product set "product=all"
if /i "%~2"=="--no-pause" set "wait=0"
if not "%~2"=="" if /i not "%~2"=="--no-pause" exit /b 2
if not "%~3"=="" exit /b 2
call "%~dp0shared\cmake.cmd" || exit /b 1
"%NXVM_CMAKE_BIN%\cmake.exe" "-DPRODUCT=%product%" -P "%~dp0..\cmake\BuildProducts.cmake"
set "result=%errorlevel%"
if "%wait%"=="1" pause
exit /b %result%
