@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 1
for %%a in (review commit commit-push push recover) do if /i "%~1"=="%%a" goto handoff
node tools\shared\desktop.js node tools\shared\entry.js delivery %*
goto finish
:handoff
node tools\shared\entry.js delivery %*
:finish
set "result=%errorlevel%"
popd
exit /b %result%
