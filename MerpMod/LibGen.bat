@echo off
setlocal
call "%~dp0HewBuildEnv.bat" "%~1" "%~2" "%~3"
if errorlevel 1 exit /b 1
rem Run the actual generator in writable project work space, not Program Files.
pushd "%BUILDDIR%"
if errorlevel 1 exit /b 1
"%TOOLBIN%\sh-elf-libgen.exe" --compiler-options=-m2e,-mrenesas,-mieee,-Os,-fdata-sections,-ffunction-sections,-falign-jumps,-fno-function-cse,-funit-at-a-time --output="%BUILDDIR%\lib%PROJNAME%.a" --select-lib=optlib --header-files=math
set "RESULT=%ERRORLEVEL%"
popd
if not "%RESULT%"=="0" (
    >"%OUTDIR%\build.failed" echo Library generation failed
    echo [ERROR] Library generation failed with errorlevel %RESULT%.
    exit /b %RESULT%
)
if not exist "%BUILDDIR%\lib%PROJNAME%.a" (
    >"%OUTDIR%\build.failed" echo Missing library output
    echo [ERROR] Library generator did not produce the requested archive.
    exit /b 1
)
echo [LIBGEN] Created "%BUILDDIR%\lib%PROJNAME%.a".
exit /b 0
