@echo off
rem Called inside the caller's SETLOCAL so these variables remain available.
rem HEW runs GNU phases in $(TCINSTALL), the v13.01 directory above sh-elf.
if "%~1"=="" exit /b 1
if "%~2"=="" exit /b 1
if "%~3"=="" exit /b 1
set "TCDIR=%CD%"
if defined MERPMOD_TC_ROOT set "TCDIR=%MERPMOD_TC_ROOT%"
set "TOOLBIN=%TCDIR%\sh-elf\bin"
if not exist "%TOOLBIN%\sh-elf-gcc.exe" (
    echo [ERROR] GNU SH toolchain not found under "%TCDIR%".
    exit /b 1
)
set "PROJDIR=%~f1"
set "CONFIGNAME=%~2"
set "PROJNAME=%~3"
set "OUTDIR=%PROJDIR%\build\%CONFIGNAME%"
set "BUILDDIR=%OUTDIR%\work"
if not exist "%BUILDDIR%" mkdir "%BUILDDIR%"
if not exist "%BUILDDIR%" exit /b 1
if exist "%OUTDIR%\link.ok" del /q "%OUTDIR%\link.ok"
if exist "%OUTDIR%\link.ok" exit /b 1
set "PATH=%TOOLBIN%;%TCDIR%\sh-elf\libexec\gcc\sh-elf\4.7-GNUSH_v13.01;%PATH%"
set "FEATURE_FLAGS="
if defined SSM_B7_WRITE_OVERRIDE (
    if not "%SSM_B7_WRITE_OVERRIDE%"=="0" if not "%SSM_B7_WRITE_OVERRIDE%"=="1" exit /b 1
    set "FEATURE_FLAGS=%FEATURE_FLAGS% -D SSM_B7_WRITE=%SSM_B7_WRITE_OVERRIDE%"
)
if defined KNOCK_SLOT_RECORDER_OVERRIDE (
    if not "%KNOCK_SLOT_RECORDER_OVERRIDE%"=="0" if not "%KNOCK_SLOT_RECORDER_OVERRIDE%"=="1" exit /b 1
    set "FEATURE_FLAGS=%FEATURE_FLAGS% -D KNOCK_SLOT_RECORDER=%KNOCK_SLOT_RECORDER_OVERRIDE%"
)
if defined SSM_EXTENDED_READ_OVERRIDE (
    if not "%SSM_EXTENDED_READ_OVERRIDE%"=="0" if not "%SSM_EXTENDED_READ_OVERRIDE%"=="1" exit /b 1
    set "FEATURE_FLAGS=%FEATURE_FLAGS% -D SSM_EXTENDED_READ=%SSM_EXTENDED_READ_OVERRIDE%"
)
if defined SSM_PORT_TEST_BUILD (
    if not "%SSM_PORT_TEST_BUILD%"=="0" if not "%SSM_PORT_TEST_BUILD%"=="1" exit /b 1
    set "FEATURE_FLAGS=%FEATURE_FLAGS% -D SSM_PORT_TEST_BUILD=%SSM_PORT_TEST_BUILD%"
)
exit /b 0
