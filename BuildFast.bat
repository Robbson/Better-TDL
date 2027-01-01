title ToDoList Fast Core Build

ECHO OFF

ECHO ToDoList Fast Core Build
ECHO ========================
ECHO:
ECHO Usage: BuildFast.bat [test]
ECHO   (no argument) builds Core\ToDoList only
ECHO   test          also builds Core\TDLTest
ECHO:

PUSHD "%~dp0"
SET REPO=%CD%

IF NOT EXIST %REPO%\Core EXIT /B 1

CALL %REPO%\FindTools.bat

IF NOT DEFINED MSBUILD (
ECHO Unable to locate MSBuild.exe!!
POPD
EXIT /B 1
)

SET CONFIG=Unicode Debug
SET PLATFORM=Win32
SET SOLUTIONDIR=%REPO%\Core\\

REM - version.h is produced by the ToDoList pre-build event; only skip it once it exists
SET PREBUILD_ARG=/p:PreBuildEventUseInBuild=false
IF NOT EXIST "%REPO%\Core\ToDoList\Unicode_Debug\version.h" SET PREBUILD_ARG=

SET BUILD_TEST=
IF /I "%~1"=="test" SET BUILD_TEST=1

%MSBUILD% "%REPO%\Core\ToDoList\ToDoList.vcxproj" /t:Build /p:Configuration="%CONFIG%" /p:Platform=%PLATFORM% "/p:SolutionDir=%SOLUTIONDIR%" /p:PostBuildEventUseInBuild=false %PREBUILD_ARG% /m /nologo /v:minimal %MSBUILD_ARCH_ARGS%
IF ERRORLEVEL 1 (
ECHO Build FAILED
POPD
EXIT /B 1
)

IF DEFINED BUILD_TEST (
%MSBUILD% "%REPO%\Core\TDLTest\TDLTest.vcxproj" /t:Build /p:Configuration="%CONFIG%" /p:Platform=%PLATFORM% "/p:SolutionDir=%SOLUTIONDIR%" /p:PostBuildEventUseInBuild=false /p:PreBuildEventUseInBuild=false /p:BuildProjectReferences=false /m /nologo /v:minimal %MSBUILD_ARCH_ARGS%
IF ERRORLEVEL 1 (
ECHO Build FAILED
POPD
EXIT /B 1
)
)

ECHO Build SUCCEEDED
POPD
EXIT /B 0
