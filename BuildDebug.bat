title ToDoList_Dev Debug Build

ECHO OFF
CLS

ECHO ToDoList_Dev Debug Build
ECHO ========================
ECHO:

PUSHD "%~dp0"
SET REPO=%CD%
ECHO REPO    = %REPO%

REM - WE USE FULL PATHS EVERYWHERE

IF NOT EXIST %REPO%\Core EXIT
IF NOT EXIST %REPO%\Plugins EXIT

REM - Use MSBuild for both core and plugins
CALL %REPO%\FindTools.bat
ECHO MSBUILD = %MSBUILD%
ECHO ARCH    = %TDL_HOST_ARCH% %MSBUILD_ARCH_ARGS%
ECHO:

IF NOT DEFINED MSBUILD (
ECHO [41m Unable to locate MSBuild.exe!![0m
ECHO:
PAUSE
EXIT
)

REM - Core app
ECHO Building ToDoList Core 
ECHO ======================
ECHO:

SET SOLUTION=%REPO%\Core\ToDoList_Core.sln
SET OUTPUT_FILE=%REPO%\Core\ToDoList\Unicode_Debug\Core_Build_Output.txt

ECHO SOLUTION = %SOLUTION%

MKDIR %REPO%\Core\ToDoList\Unicode_Debug 2> NUL
DEL %OUTPUT_FILE% 2> NUL

%MSBUILD% %SOLUTION% /restore /t:Build /p:Configuration="Unicode Debug" /p:Platform="Win32" /m /v:normal %MSBUILD_ARCH_ARGS% > %OUTPUT_FILE%
ECHO:

REM - Check for compile errors
FINDSTR /C:"): error" %OUTPUT_FILE%
IF %errorlevel%==1 (

REM - Check for link errors
FINDSTR /C:": fatal error" %OUTPUT_FILE%
IF %errorlevel%==1 (

REM - Check for general errors
FINDSTR /C:"Build FAILED." %OUTPUT_FILE%
)
)

IF %errorlevel%==0 (
ECHO [41m Build FAILED[0m
ECHO:
REM Open the log
%OUTPUT_FILE%
PAUSE
EXIT
)

REM SUCCESS!
ECHO [42m Build SUCCEEDED[0m

REM Run units tests
ECHO:
ECHO Running Unit Tests
ECHO ==================
ECHO:

SET TDLTEST=%REPO%\Core\TDLTest\Unicode_Debug\TDLTest.exe
SET OUTPUT_FILE=%REPO%\Core\TDLTest\Unicode_Debug\Test_Output.txt

DEL %OUTPUT_FILE% 2> NUL

%TDLTEST% > %OUTPUT_FILE%

REM - Check for test errors
FINDSTR /C:"tests FAILED" %OUTPUT_FILE%

IF %errorlevel%==0 (
ECHO [41m Tests FAILED[0m
ECHO:
REM Open the log
%OUTPUT_FILE%
PAUSE
EXIT
)

REM - Check for test success
FINDSTR /C:"tests SUCCEEDED" %OUTPUT_FILE% > nul

IF %errorlevel%==1 (
ECHO [41m Test Results EMPTY[0m
ECHO:
PAUSE
EXIT
)

REM SUCCESS!
ECHO [42m Tests SUCCEEDED[0m
ECHO:

REM - Build plugins using MSBuild
ECHO Building ToDoList Plugins
ECHO =========================
ECHO:

SET SOLUTION=%REPO%\Plugins\ToDoList_Plugins.sln
SET OUTPUT_FILE=%REPO%\Plugins\Debug\Build_Output.txt

ECHO SOLUTION = %SOLUTION%
ECHO:

MKDIR %REPO%\Plugins\Debug 2> NUL
DEL %OUTPUT_FILE% 2> NUL

SET TDL_TFM_ARG=
IF DEFINED TDL_DOTNET_TFM SET TDL_TFM_ARG=/p:TargetFrameworkVersion=%TDL_DOTNET_TFM%

%MSBUILD% %SOLUTION% /t:Build /p:Configuration=Debug /p:Platform="Mixed Platforms" /p:PlatformToolset=v143 /m /v:normal %TDL_TFM_ARG% %MSBUILD_ARCH_ARGS% > %OUTPUT_FILE%

REM - Check for compile errors
FINDSTR /C:"): error" %OUTPUT_FILE%
IF %errorlevel%==1 (

REM - Check for link errors
FINDSTR /C:": fatal error" %OUTPUT_FILE%
IF %errorlevel%==1 (

REM - Check for general errors
FINDSTR /C:"Build FAILED." %OUTPUT_FILE%
)
)

IF %errorlevel%==0 (
ECHO [41m Build FAILED[0m
ECHO:
REM Open the log
%OUTPUT_FILE%
PAUSE
EXIT
)

REM SUCCESS!
ECHO [42m Build SUCCEEDED[0m
ECHO:

PAUSE
POPD
