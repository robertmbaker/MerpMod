@ECHO OFF

set TARGETROM=%1
set BUILDCONFIG=%2
set MMVERSION=%3

REM Set the environment variable RLIVETUNER if RLiveTuner is installed somewhere else.
if not defined RLIVETUNER set "RLIVETUNER=C:\Program Files\RLiveTuner\rt-app.exe"

REM Use map file to generate/update ECU header file and linker script file
"%RLIVETUNER%" ecumaptool ".\Targets\idatohew.xml" ".\Targets\%TARGETROM%\%TARGETROM%.map" ".\Targets\%TARGETROM%\%TARGETROM%.h" ".\Targets\%TARGETROM%\%TARGETROM%.txt" %TARGETROM% %BUILDCONFIG% %MMVERSION% --defs "%~dp0..\..\SubaruDefs"
if errorlevel 1 exit /b 1

REM Copy a template config to the target ROM folder if necessary
IF NOT EXIST ".\Targets\%TARGETROM%\%TARGETROM%Config.h" (
    Copy ".\Targets\TemplateConfig.h" ".\Targets\%TARGETROM%\%TARGETROM%Config.h"
)