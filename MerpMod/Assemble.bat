@echo off
setlocal
set "FILEPATH=%~f1"
set "FILENAME=%~2"
set "FILEDIR=%~f3"
call "%~dp0HewBuildEnv.bat" "%~4" "%~5" "MerpMod"
if errorlevel 1 exit /b 1
set FLAGS=-I "%BUILDDIR%" -I "%PROJDIR%\asm" -I "%FILEDIR%" --gdwarf2 -o "%BUILDDIR%\%FILENAME%.o"
if exist "%FILEDIR%\%FILENAME%.flags" set /P FLAGS=<"%FILEDIR%\%FILENAME%.flags"
set "EXPECTED=%BUILDDIR%\%FILENAME%.o"
if exist "%EXPECTED%" del /q "%EXPECTED%"
call "%TOOLBIN%\sh-elf-as.exe" %FLAGS% --isa=sh2e --big --fatal-warnings --renesas "%FILEPATH%"
if errorlevel 1 goto :assemble_failed
if not exist "%EXPECTED%" (
    >"%OUTDIR%\build.failed" echo Missing assembler output
    echo [ERROR] Assembler did not produce "%EXPECTED%".
    exit /b 1
)
exit /b 0
:assemble_failed
set "RESULT=%ERRORLEVEL%"
>"%OUTDIR%\build.failed" echo Assembly failed
if exist "%EXPECTED%" del /q "%EXPECTED%"
echo [ERROR] Assembly failed for "%FILEPATH%" with errorlevel %RESULT%.
exit /b %RESULT%
