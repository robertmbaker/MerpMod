@echo off
setlocal
set "FILEPATH=%~f1"
set "FILENAME=%~2"
set "FILEDIR=%~f3"
call "%~dp0HewBuildEnv.bat" "%~4" "%~5" "MerpMod"
if errorlevel 1 exit /b 1
set FLAGS=-Wall -c -x c -m2e -mb -mrenesas -mieee -I "%TCDIR%\sh-elf\sh-elf\optlibinc" -I "%PROJDIR%\include" -I "%PROJDIR%\Targets\%CONFIGNAME%" -D _TARGET_HEADER_=%CONFIGNAME%.h -nostdinc -g -g2 -o "%BUILDDIR%\%FILENAME%.o"
if exist "%FILEDIR%\%FILENAME%.winflags" set /P FLAGS=<"%FILEDIR%\%FILENAME%.winflags"
set "EXPECTED=%BUILDDIR%\%FILENAME%.o"
if exist "%FILEDIR%\%FILENAME%.asmflags" set "EXPECTED=%BUILDDIR%\%FILENAME%.s"
if exist "%EXPECTED%" del /q "%EXPECTED%"
rem CALL expands the trusted source .winflags placeholders after reading them.
rem Feature overrides apply to ordinary C AND generated assembly configuration.
call "%TOOLBIN%\sh-elf-gcc.exe" %FLAGS% -mb %FEATURE_FLAGS% "%FILEPATH%"
if errorlevel 1 goto :compile_failed
if not exist "%EXPECTED%" (
    >"%OUTDIR%\build.failed" echo Missing compiler output
    echo [ERROR] Compiler did not produce "%EXPECTED%".
    exit /b 1
)
exit /b 0
:compile_failed
set "RESULT=%ERRORLEVEL%"
>"%OUTDIR%\build.failed" echo Compilation failed
if exist "%EXPECTED%" del /q "%EXPECTED%"
echo [ERROR] Compilation failed for "%FILEPATH%" with errorlevel %RESULT%.
exit /b %RESULT%
