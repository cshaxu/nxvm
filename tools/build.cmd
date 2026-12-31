@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "product=%~1"
set "wait=1"
set "component="
if /i "%product%"=="--from" (
    set "component=%~2"
    shift /1
) else if /i "%product%"=="component" (
    set "component=%~2"
    shift /1
)
if /i "%product%"=="--no-pause" (
    set "product=all"
    set "wait=0"
)
if /i "%product:~0,4%"=="app-" (
    set "component=%product%"
    set "product=--from"
)
if not defined product set "product=all"
if /i "%~2"=="--no-pause" set "wait=0"
if not "%~2"=="" if /i not "%~2"=="--no-pause" exit /b 2
if not "%~3"=="" exit /b 2
if /i "%product%"=="--from" (
    pushd "%~dp0.." || exit /b 1
    node tools\shared\layers.js "%component%"
    goto finish
)
if defined NXVM_CMAKE_BIN set "PATH=%NXVM_CMAKE_BIN%;%PATH%"
node "%~dp0shared\desktop.js" cmake.exe "-DPRODUCT=%product%" "-DCOMPONENT=%component%" -P "%~dp0..\cmake\BuildProducts.cmake"
:finish
set "result=%errorlevel%"
if /i "%product%"=="--from" popd
if "%wait%"=="1" pause
exit /b %result%
