@echo off
setlocal
call "%~dp0HewBuildEnv.bat" "%~1" "%~2" "%~3"
if errorlevel 1 exit /b 1
rem Never let a failed build leave publishable stale link products.
if exist "%OUTDIR%\link.ok" del /q "%OUTDIR%\link.ok"
if exist "%OUTDIR%\%PROJNAME%.x" del /q "%OUTDIR%\%PROJNAME%.x"
if exist "%OUTDIR%\%PROJNAME%.mot" del /q "%OUTDIR%\%PROJNAME%.mot"
if exist "%OUTDIR%\build.failed" (
    echo [ERROR] Earlier build phase failed; run a full rebuild.
    exit /b 1
)
if not exist "%BUILDDIR%\lib%PROJNAME%.a" (
    echo [ERROR] Required archive missing: "%BUILDDIR%\lib%PROJNAME%.a".
    exit /b 1
)
if not exist "%BUILDDIR%\*.o" (
    echo [ERROR] No object files found for %CONFIGNAME%.
    exit /b 1
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0HewLinkInputs.ps1" "%PROJDIR%" "%CONFIGNAME%" "%PROJNAME%"
if errorlevel 1 exit /b 1
rem Relative leaf names avoid GNU response-file backslash escape processing.
pushd "%BUILDDIR%"
if errorlevel 1 exit /b 1
set FLAGS=-L "%TCDIR%\sh-elf\lib\gcc\sh-elf\4.7-GNUSH_v13.01" -L "%TCDIR%\sh-elf\lib\gcc\sh-elf\4.7-GNUSH_v13.01\mrenesas\m2e" -L "%BUILDDIR%" -renesas --start-group -l "%PROJNAME%" -l gcc-Os-4-200 -l gcc --end-group -e _ResetHandler -T "%PROJDIR%\include\LinkerScript.txt" -T "%PROJDIR%\Targets\%CONFIGNAME%\%CONFIGNAME%.txt"
echo [LINK] Generating executable...
"%TOOLBIN%\sh-elf-ld.exe" @"%BUILDDIR%\hew-link.rsp" -EB %FLAGS% -o "%OUTDIR%\%PROJNAME%.x" -Map "%OUTDIR%\%PROJNAME%.map"
if errorlevel 1 goto :link_failed
echo [LINK] Generating S-record...
rem S-record has no endian-specific output target. Input objects stay big-endian.
"%TOOLBIN%\sh-elf-ld.exe" @"%BUILDDIR%\hew-link.rsp" %FLAGS% --oformat srec -o "%OUTDIR%\%PROJNAME%.mot"
if errorlevel 1 goto :link_failed
if not exist "%OUTDIR%\%PROJNAME%.x" goto :missing_output
if not exist "%OUTDIR%\%PROJNAME%.mot" goto :missing_output
popd
>"%OUTDIR%\link.ok" echo %CONFIGNAME% %PROJNAME%
if errorlevel 1 exit /b 1
if not exist "%OUTDIR%\link.ok" exit /b 1
echo [LINK] Completed successfully.
exit /b 0

:missing_output
popd
echo [ERROR] Linker output missing.
exit /b 1

:link_failed
set "RESULT=%ERRORLEVEL%"
popd
if exist "%OUTDIR%\%PROJNAME%.x" del /q "%OUTDIR%\%PROJNAME%.x"
if exist "%OUTDIR%\%PROJNAME%.mot" del /q "%OUTDIR%\%PROJNAME%.mot"
echo [ERROR] Linker failed with errorlevel %RESULT%.
exit /b %RESULT%
