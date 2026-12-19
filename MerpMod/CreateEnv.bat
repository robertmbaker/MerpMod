@echo off
setlocal
if "%~1"=="" exit /b 1
set "OUTDIR=%~dp0build\%~1"
if not exist "%OUTDIR%\work" mkdir "%OUTDIR%\work"
if not exist "%OUTDIR%\work" exit /b 1
if exist "%OUTDIR%\link.ok" del /q "%OUTDIR%\link.ok"
if exist "%OUTDIR%\link.ok" exit /b 1
if exist "%OUTDIR%\build.failed" del /q "%OUTDIR%\build.failed"
if exist "%OUTDIR%\build.failed" exit /b 1
if not exist "%~dp0TestRom" mkdir "%~dp0TestRom"
if not exist "%~dp0TestRom" exit /b 1
exit /b 0
