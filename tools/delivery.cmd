@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 1
node tools\shared\entry.js delivery %*
set "result=%errorlevel%"
popd
exit /b %result%
