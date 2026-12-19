@echo off
setlocal
if "%~1"=="" exit /b 1
if "%~2"=="" exit /b 1
if "%~3"=="" exit /b 1
set "TARGETROM=%~1"
set "BUILDCONFIG=%~2"
set "PROJNAME=%~3"
set "LINKDIR=%~dp0build\%TARGETROM%"
if not exist "%LINKDIR%\link.ok" (
    echo [ERROR] No successful link for %TARGETROM%; ROM update refused.
    exit /b 1
)
if not exist "%LINKDIR%\%PROJNAME%.x" exit /b 1
if not exist "%LINKDIR%\%PROJNAME%.mot" exit /b 1
set "OEM=%~dp0..\..\SubaruRoms\OEM\%TARGETROM%.bin"
set "SHARPTUNE=%~dp0..\SharpTune.exe"
if not exist "%OEM%" (
    echo [ERROR] OEM ROM missing: "%OEM%".
    exit /b 1
)
if not exist "%SHARPTUNE%" (
    echo [ERROR] SharpTune missing: "%SHARPTUNE%".
    exit /b 1
)
rem Keep SharpTune in its standard TestRom working directory for SubaruDefs.
rem Stage explicit inputs so failed packaging cannot overwrite the last ROM.
set "TESTROM=%~dp0TestRom"
set "DEST=%TESTROM%\%TARGETROM%\%BUILDCONFIG%"
set "STAGE=%DEST%\package-%RANDOM%-%RANDOM%"
if exist "%STAGE%" (
    echo [ERROR] Previous pending update exists; inspect it before retrying: "%STAGE%".
    exit /b 1
)
mkdir "%STAGE%"
if errorlevel 1 exit /b 1
copy /y "%LINKDIR%\%PROJNAME%.mot" "%STAGE%\partial-patch.mot" >nul
if errorlevel 1 exit /b 1
copy /y "%OEM%" "%STAGE%\patched.bin" >nul
if errorlevel 1 exit /b 1
pushd "%TESTROM%"
if errorlevel 1 exit /b 1
rem SharpTune writes these fixed relative filenames. Never clobber older files.
for %%F in (oem.bin reverted.bin) do if exist "%%F" (
    echo [ERROR] Existing SharpTune scratch file: "%TESTROM%\%%F".
    popd
    exit /b 1
)
>"%STAGE%\package.started" echo SharpTune launch
if errorlevel 1 (
    popd
    exit /b 1
)
"%SHARPTUNE%" rommod hewbuild "%STAGE%\partial-patch.mot" "%STAGE%\patched.bin" "%BUILDCONFIG%" >"%STAGE%\update.log" 2>&1
set "RESULT=%ERRORLEVEL%"
set "MOVEFAILED="
for %%F in (oem.bin reverted.bin) do if exist "%%F" (
    move "%%F" "%STAGE%\%%F" >nul
    if errorlevel 1 set "MOVEFAILED=1"
)
popd
if not "%RESULT%"=="0" (
    echo [ERROR] SharpTune exited %RESULT%; inspect "%STAGE%\update.log".
    exit /b %RESULT%
)
if defined MOVEFAILED (
    echo [ERROR] Could not archive SharpTune scratch files; ROM not published.
    exit /b 1
)
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0HewVerifyPackage.ps1" "%TESTROM%" "%STAGE%" "%TARGETROM%" "%BUILDCONFIG%" "%OEM%"
if errorlevel 1 exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0HewPublishRom.ps1" "%STAGE%\patched.bin" "%DEST%\patched.bin" "%STAGE%\previous-patched.bin"
if errorlevel 1 exit /b 1
echo [UPDATE] Completed successfully. Full packaging evidence retained in "%STAGE%".
exit /b 0
