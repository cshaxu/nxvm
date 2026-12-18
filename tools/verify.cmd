@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 1
node tools\nxvm\verify_windows.js %*
set "result=%errorlevel%"
popd
exit /b %result%
